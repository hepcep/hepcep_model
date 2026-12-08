/*
 * snapshot_tests.cpp
 *
 * Unit tests of the CSV network snapshot writer (verification plan T3.4): the
 * snapshot of the ERGM fixture network equals the fixture edge list and person
 * table, rows are sorted, a person not activated is absent, and the tick list
 * parser accepts and rejects the expected values.
 *
 * Fixture (test_data/): ergm_fixture_catalog.csv and ergm_fixture_edges.csv, as
 * in ergm_tests.cpp. Run from the build directory.
 */

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

#include "gtest/gtest.h"

#include "repast_hpc/Properties.h"
#include "chi_sim/Parameters.h"

#include "ERGMNetwork.h"
#include "HCPerson.h"
#include "Network.h"
#include "NetworkSnapshot.h"
#include "PersonDataLoader.h"
#include "parameters_constants.h"

using namespace hepcep;

namespace {

const std::string CATALOG = "../test_data/ergm_fixture_catalog.csv";
const std::string EDGES = "../test_data/ergm_fixture_edges.csv";
const std::string EDGES_OUT = "snapshot_test_edges.csv";
const std::string NODES_OUT = "snapshot_test_nodes.csv";

struct EdgeRow {
	int tick;
	unsigned int source;
	unsigned int target;
	double ends_at;
	std::string ends_at_text;
};

struct NodeRow {
	int tick;
	unsigned int id;
	double age;
	std::string age_text;
	std::string hcv_state;
};

void init_parameters() {
	repast::Properties props("../config/model.props");
	props.putProperty(IMMUNOLOGY_TYPE, std::string("APK"));
	chi_sim::Parameters::initialize(props);
}

std::vector<std::string> split(const std::string& line) {
	std::vector<std::string> fields;
	std::stringstream ss(line);
	std::string field;
	while (std::getline(ss, field, ',')) fields.push_back(field);
	return fields;
}

std::vector<EdgeRow> read_edges(const std::string& fname, std::string& header) {
	std::ifstream in(fname);
	std::getline(in, header);
	std::vector<EdgeRow> rows;
	std::string line;
	while (std::getline(in, line)) {
		auto f = split(line);
		EXPECT_EQ(4u, f.size());
		rows.push_back({std::stoi(f[0]), (unsigned int) std::stoul(f[1]), (unsigned int) std::stoul(f[2]),
			std::stod(f[3]), f[3]});
	}
	return rows;
}

std::vector<NodeRow> read_nodes(const std::string& fname, std::string& header) {
	std::ifstream in(fname);
	std::getline(in, header);
	std::vector<NodeRow> rows;
	std::string line;
	while (std::getline(in, line)) {
		auto f = split(line);
		EXPECT_EQ(4u, f.size());
		rows.push_back({std::stoi(f[0]), (unsigned int) std::stoul(f[1]), std::stod(f[2]), f[2], f[3]});
	}
	return rows;
}

// Fixture network: persons with id = vertex name, edges in edge-list order with
// ends_at = 400 + 1.23456789 * k for the k-th edge created.
struct Fixture {
	NetworkPtr<HCPerson> network = std::make_shared<Network<HCPerson>>(true);
	std::vector<HCPersonData> data;
	std::map<unsigned int, PersonPtr> persons;
	std::map<std::pair<unsigned int, unsigned int>, double> ends_at;

	Fixture(const std::vector<unsigned int>& skip = {}) {
		init_parameters();
		loadPersonData(CATALOG, data, "ERGM");
		PWIDEdgeList edges;
		load_pwid_edge_data(EDGES, edges);
		for (auto& row : data) {
			unsigned int id = row.ergm_vertex_name;
			if (std::find(skip.begin(), skip.end(), id) != skip.end()) continue;
			auto person = std::make_shared<HCPerson>(id, row);
			persons[id] = person;
			network->addVertex(person);
		}
		unsigned int k = 0;
		auto net = network;
		auto& ends = ends_at;
		construct_ergm_network(persons, data, edges, network,
			[net, &ends, &k](const PersonPtr& p1, const PersonPtr& p2) {
				auto edge = net->addEdge(p1, p2);
				double value = 400 + 1.23456789 * k++;
				edge->putAttribute("ends_at", value);
				ends[{p1->id(), p2->id()}] = value;
			});
	}
};

void check_snapshot(const Fixture& fx, const std::vector<EdgeRow>& edge_rows,
		const std::vector<NodeRow>& node_rows, int tick) {
	// Edges: one row per directed edge, sorted by source then target
	ASSERT_EQ(fx.ends_at.size(), edge_rows.size());
	auto expected = fx.ends_at.begin();  // std::map order = (source, target)
	const std::regex four_decimals("^[0-9]+\\.[0-9]{4}$");
	for (auto& row : edge_rows) {
		EXPECT_EQ(tick, row.tick);
		EXPECT_EQ(expected->first.first, row.source);
		EXPECT_EQ(expected->first.second, row.target);
		EXPECT_NEAR(expected->second, row.ends_at, 5e-5);
		EXPECT_TRUE(std::regex_match(row.ends_at_text, four_decimals)) << row.ends_at_text;
		++expected;
	}

	// Nodes: one row per person, sorted by id
	ASSERT_EQ(fx.persons.size(), node_rows.size());
	auto person = fx.persons.begin();
	for (auto& row : node_rows) {
		EXPECT_EQ(tick, row.tick);
		EXPECT_EQ(person->first, row.id);
		EXPECT_NEAR(person->second->getAge(), row.age, 5e-5);
		EXPECT_TRUE(std::regex_match(row.age_text, four_decimals)) << row.age_text;
		std::ostringstream state;
		state << person->second->getHCVState();
		EXPECT_EQ(state.str(), row.hcv_state);
		++person;
	}
}

} // namespace

TEST(SnapshotTests, testFixtureSnapshot) {
	Fixture fx;
	ASSERT_EQ(20u, fx.persons.size());
	ASSERT_EQ(19u, fx.ends_at.size());
	{
		NetworkSnapshotWriter writer(EDGES_OUT, NODES_OUT);
		writer.write(0, fx.network);
	}
	std::string edge_header, node_header;
	auto edge_rows = read_edges(EDGES_OUT, edge_header);
	auto node_rows = read_nodes(NODES_OUT, node_header);
	EXPECT_EQ("tick,source,target,ends_at", edge_header);
	EXPECT_EQ("tick,id,age,hcv_state", node_header);
	check_snapshot(fx, edge_rows, node_rows, 0);

	// Same edge set as the fixture edge list (file order 1 -> 2, 3; 2 -> 1; ...)
	std::set<std::pair<unsigned int, unsigned int>> listed = {
		{1, 2}, {1, 3}, {2, 1}, {3, 4}, {3, 5}, {3, 6}, {5, 7}, {7, 8}, {7, 9}, {7, 10},
		{10, 3}, {12, 13}, {13, 14}, {13, 15}, {13, 16}, {16, 12}, {17, 18}, {18, 19}, {19, 17}};
	std::set<std::pair<unsigned int, unsigned int>> written;
	for (auto& row : edge_rows) written.insert({row.source, row.target});
	EXPECT_EQ(listed, written);
	std::remove(EDGES_OUT.c_str());
	std::remove(NODES_OUT.c_str());
}

TEST(SnapshotTests, testTwoSnapshots) {
	Fixture fx;
	NetworkSnapshotWriter writer(EDGES_OUT, NODES_OUT);
	writer.write(0, fx.network);
	Fixture fx0 = fx;

	// Remove vertex 7 (edges 5 -> 7, 7 -> 8, 7 -> 9, 7 -> 10) and write a second block
	fx.network->removeVertex(7u);
	fx.persons.erase(7);
	for (auto it = fx.ends_at.begin(); it != fx.ends_at.end();) {
		if (it->first.first == 7 || it->first.second == 7) it = fx.ends_at.erase(it);
		else ++it;
	}
	writer.write(366, fx.network);
	writer.close();

	std::string edge_header, node_header;
	auto edge_rows = read_edges(EDGES_OUT, edge_header);
	auto node_rows = read_nodes(NODES_OUT, node_header);
	ASSERT_EQ(19u + 15u, edge_rows.size());
	ASSERT_EQ(20u + 19u, node_rows.size());
	check_snapshot(fx0, std::vector<EdgeRow>(edge_rows.begin(), edge_rows.begin() + 19),
		std::vector<NodeRow>(node_rows.begin(), node_rows.begin() + 20), 0);
	check_snapshot(fx, std::vector<EdgeRow>(edge_rows.begin() + 19, edge_rows.end()),
		std::vector<NodeRow>(node_rows.begin() + 20, node_rows.end()), 366);
	std::remove(EDGES_OUT.c_str());
	std::remove(NODES_OUT.c_str());
}

TEST(SnapshotTests, testPersonNotActivated) {
	Fixture fx({3});
	ASSERT_EQ(19u, fx.persons.size());
	ASSERT_EQ(14u, fx.ends_at.size());  // 1 -> 3, 3 -> 4, 3 -> 5, 3 -> 6, 10 -> 3 skipped
	{
		NetworkSnapshotWriter writer(EDGES_OUT, NODES_OUT);
		writer.write(0, fx.network);
	}
	std::string edge_header, node_header;
	auto edge_rows = read_edges(EDGES_OUT, edge_header);
	auto node_rows = read_nodes(NODES_OUT, node_header);
	check_snapshot(fx, edge_rows, node_rows, 0);
	for (auto& row : node_rows) EXPECT_NE(3u, row.id);
	for (auto& row : edge_rows) {
		EXPECT_NE(3u, row.source);
		EXPECT_NE(3u, row.target);
	}
	std::remove(EDGES_OUT.c_str());
	std::remove(NODES_OUT.c_str());
}

TEST(SnapshotTests, testParseSnapshotTicks) {
	EXPECT_EQ(std::vector<int>({0, 366, 2190, 4015}), parse_snapshot_ticks("0, 366,2190 ,4015"));
	EXPECT_TRUE(parse_snapshot_ticks("").empty());
	EXPECT_TRUE(parse_snapshot_ticks(" ").empty());
	EXPECT_THROW(parse_snapshot_ticks("366.5"), std::invalid_argument);
	EXPECT_THROW(parse_snapshot_ticks("-1"), std::invalid_argument);
	EXPECT_THROW(parse_snapshot_ticks("0,abc"), std::invalid_argument);
	EXPECT_THROW(parse_snapshot_ticks("END"), std::invalid_argument);
}
