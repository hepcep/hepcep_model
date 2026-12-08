/*
 * ergm_tests.cpp
 *
 * Unit tests of the ERGM PWID input (verification plan T3.2, step 5): catalog and edge
 * list loading, rejection of a category text in Daily_injection_intensity (D36), network
 * construction from the edge list, persons not activated (D37) and the catalog degree
 * targets used for arriving persons.
 *
 * Fixture (test_data/): ergm_fixture_catalog.csv, the first 20 rows of the prepared catalog
 * data/ergm_pwid_catalog_may212026_hepcep.csv; ergm_fixture_catalog_category.csv, the same
 * rows with a category text in row 5; ergm_fixture_edges.csv, 19 edges with a reciprocal
 * pair (1, 2) and two vertices without edges (11, 20). Run from the build directory
 * (paths are relative to it, as in network_tests.cpp).
 */

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include "gtest/gtest.h"

#include "repast_hpc/Properties.h"
#include "chi_sim/Parameters.h"

#include "ERGMNetwork.h"
#include "HCPerson.h"
#include "Network.h"
#include "PersonDataLoader.h"
#include "parameters_constants.h"

using namespace hepcep;

namespace {

const std::string CATALOG = "../test_data/ergm_fixture_catalog.csv";
const std::string CATALOG_CATEGORY = "../test_data/ergm_fixture_catalog_category.csv";
const std::string EDGES = "../test_data/ergm_fixture_edges.csv";
const unsigned int N = 20;
const unsigned int N_EDGES = 19;

// Edge-list degrees of vertices 1..20 (index 0 unused)
const std::vector<unsigned int> IN_DEGREE  = {0, 1, 1, 2, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0};
const std::vector<unsigned int> OUT_DEGREE = {0, 2, 1, 3, 0, 1, 0, 3, 0, 0, 1, 0, 1, 3, 0, 0, 1, 1, 1, 1, 0};

void init_parameters() {
	repast::Properties props("../config/model.props");
	props.putProperty(IMMUNOLOGY_TYPE, std::string("APK"));
	chi_sim::Parameters::initialize(props);
}

// Persons with id = ERGM vertex name, added to the network, as PersonCreator does on
// activation. Rows listed in skip are left out (persons not activated).
std::map<unsigned int, PersonPtr> make_persons(std::vector<HCPersonData>& data,
		NetworkPtr<HCPerson> network, const std::vector<unsigned int>& skip = {}) {
	std::map<unsigned int, PersonPtr> persons;
	for (auto& row : data) {
		unsigned int id = row.ergm_vertex_name;
		if (std::find(skip.begin(), skip.end(), id) != skip.end()) continue;
		auto person = std::make_shared<HCPerson>(id, row);
		persons[id] = person;
		network->addVertex(person);
	}
	return persons;
}

ConnectFunction add_edge(NetworkPtr<HCPerson> network) {
	return [network](const PersonPtr& p1, const PersonPtr& p2) { network->addEdge(p1, p2); };
}

} // namespace

TEST(ERGMTests, testLoadCatalog) {
	init_parameters();
	std::vector<HCPersonData> data;
	loadPersonData(CATALOG, data, "ERGM");

	ASSERT_EQ(N, data.size());
	for (unsigned int i = 0; i < N; i++) {
		ASSERT_EQ((int)(i + 1), data[i].ergm_vertex_name);
		ASSERT_EQ(0u, data[i].drug_inDegree);
		ASSERT_EQ(0u, data[i].drug_outDegree);
	}
	// Row 1: 23.08074457,18,Male,NHWhite,nonHR,60644,susceptible,0,0,2,1,1
	ASSERT_DOUBLE_EQ(23.08074457, data[0].age);
	ASSERT_DOUBLE_EQ(18, data[0].ageStarted);
	ASSERT_EQ("Male", data[0].gender);
	ASSERT_EQ("NHWhite", data[0].race);
	ASSERT_EQ("nonHR", data[0].syringeSource);
	ASSERT_EQ(60644u, data[0].zipCode);
	ASSERT_EQ(HCVState::SUSCEPTIBLE, data[0].hcvState);
	ASSERT_DOUBLE_EQ(2, data[0].injectionIntensity);
	ASSERT_DOUBLE_EQ(1, data[0].fractionReceptSharing);

	// Intensities of the four categories (decision 27)
	ASSERT_EQ(5.0 / 7.0, data[2].injectionIntensity);   // >3 to 6x/week
	ASSERT_DOUBLE_EQ(3, data[3].injectionIntensity);    // more than twice a day
	ASSERT_EQ(2.0 / 7.0, data[4].injectionIntensity);   // 3x/week or less
	ASSERT_DOUBLE_EQ(1, data[13].injectionIntensity);   // once or twice a day
	ASSERT_DOUBLE_EQ(0.100000001490116, data[1].fractionReceptSharing);

	// Early career: Age - Age_Started below the maturity threshold
	double threshold = chi_sim::Parameters::instance()->getDoubleParameter(MATURITY_THRESHOLD);
	for (auto& row : data) {
		ASSERT_EQ((row.age - row.ageStarted) < threshold, row.early_career);
	}
}

TEST(ERGMTests, testRejectCategoryText) {
	init_parameters();
	std::vector<HCPersonData> data;
	try {
		loadPersonData(CATALOG_CATEGORY, data, "ERGM");
		FAIL() << "category text accepted";
	}
	catch (std::runtime_error& e) {
		std::string msg(e.what());
		ASSERT_NE(std::string::npos, msg.find("more than twice a day"));
		ASSERT_NE(std::string::npos, msg.find(CATALOG_CATEGORY));
		ASSERT_NE(std::string::npos, msg.find("line 6"));   // row 5 after the header
	}
}

TEST(ERGMTests, testParseNumericField) {
	ASSERT_DOUBLE_EQ(0.133333333, parse_numeric_field("0.133333333", "f", 2, "c"));
	ASSERT_DOUBLE_EQ(7, parse_numeric_field("7\r", "f", 2, "c"));
	ASSERT_THROW(parse_numeric_field("", "f", 2, "c"), std::runtime_error);
	ASSERT_THROW(parse_numeric_field("3x/week or less", "f", 2, "c"), std::runtime_error);
	ASSERT_THROW(parse_numeric_field("2 per day", "f", 2, "c"), std::runtime_error);
}

TEST(ERGMTests, testLoadEdges) {
	PWIDEdgeList edges;
	load_pwid_edge_data(EDGES, edges);

	ASSERT_EQ(12u, edges.size());
	ASSERT_EQ(1u, edges[0].first);
	ASSERT_EQ((std::vector<unsigned int>{2, 3}), edges[0].second);
	ASSERT_EQ(3u, edges[2].first);
	ASSERT_EQ((std::vector<unsigned int>{4, 5, 6}), edges[2].second);
	ASSERT_EQ(19u, edges[11].first);
	ASSERT_EQ((std::vector<unsigned int>{17}), edges[11].second);

	unsigned int count = 0;
	for (auto& row : edges) count += row.second.size();
	ASSERT_EQ(N_EDGES, count);
}

TEST(ERGMTests, testLoadEdgesCRLF) {
	// The edge list in data/ has CRLF line endings in the working copy and LF in git
	std::string fname = "../test_data/ergm_fixture_edges_crlf.tmp";
	{
		std::ifstream in(EDGES);
		std::ofstream out(fname, std::ios::binary);
		std::string line;
		while (std::getline(in, line)) out << line << "\r\n";
	}
	PWIDEdgeList lf, crlf;
	load_pwid_edge_data(EDGES, lf);
	load_pwid_edge_data(fname, crlf);
	std::remove(fname.c_str());
	ASSERT_EQ(lf, crlf);
}

TEST(ERGMTests, testConstructNetwork) {
	init_parameters();
	std::vector<HCPersonData> data;
	loadPersonData(CATALOG, data, "ERGM");
	PWIDEdgeList edges;
	load_pwid_edge_data(EDGES, edges);

	NetworkPtr<HCPerson> network = std::make_shared<Network<HCPerson>>(true);
	auto persons = make_persons(data, network);
	ERGMNetworkCounts counts = construct_ergm_network(persons, data, edges, network, add_edge(network));

	ASSERT_EQ(N_EDGES, counts.edges_listed);
	ASSERT_EQ(N_EDGES, counts.edges_created);
	ASSERT_EQ(0u, counts.edges_skipped);
	ASSERT_EQ(N_EDGES, network->edgeCount());

	// Every listed edge exists, in its direction; the reciprocal pair has both
	for (auto& row : edges) {
		for (unsigned int t : row.second) {
			ASSERT_TRUE(network->hasEdge(row.first, t)) << row.first << " -> " << t;
		}
	}
	ASSERT_TRUE(network->hasEdge(1, 2));
	ASSERT_TRUE(network->hasEdge(2, 1));
	ASSERT_FALSE(network->hasEdge(3, 1));

	for (unsigned int v = 1; v <= N; v++) {
		PersonPtr& p = persons[v];
		ASSERT_EQ(IN_DEGREE[v], network->inEdgeCount(p)) << v;
		ASSERT_EQ(OUT_DEGREE[v], network->outEdgeCount(p)) << v;
		// Person degree targets: realized degrees
		ASSERT_EQ(IN_DEGREE[v], p->getDrugReceptDegree()) << v;
		ASSERT_EQ(OUT_DEGREE[v], p->getDrugGivingDegree()) << v;
		// Catalog rows: edge-list degrees
		ASSERT_EQ(IN_DEGREE[v], data[v - 1].drug_inDegree) << v;
		ASSERT_EQ(OUT_DEGREE[v], data[v - 1].drug_outDegree) << v;
	}
	// Vertices without edges
	ASSERT_EQ(0u, persons[11]->getDrugReceptDegree());
	ASSERT_EQ(0u, persons[20]->getDrugGivingDegree());
}

TEST(ERGMTests, testPersonNotActivated) {
	init_parameters();
	std::vector<HCPersonData> data;
	loadPersonData(CATALOG, data, "ERGM");
	PWIDEdgeList edges;
	load_pwid_edge_data(EDGES, edges);

	// Vertex 3 is not activated: edges 1->3, 10->3, 3->4, 3->5, 3->6 are skipped
	NetworkPtr<HCPerson> network = std::make_shared<Network<HCPerson>>(true);
	auto persons = make_persons(data, network, {3});
	ASSERT_EQ(N - 1, persons.size());
	ERGMNetworkCounts counts = construct_ergm_network(persons, data, edges, network, add_edge(network));

	ASSERT_EQ(N_EDGES, counts.edges_listed);
	ASSERT_EQ(5u, counts.edges_skipped);
	ASSERT_EQ(N_EDGES - 5, counts.edges_created);
	ASSERT_EQ(N_EDGES - 5, network->edgeCount());

	// The other edges are in place
	ASSERT_TRUE(network->hasEdge(1, 2));
	ASSERT_TRUE(network->hasEdge(5, 7));
	ASSERT_TRUE(network->hasEdge(7, 10));

	// Realized degrees of the partners of vertex 3
	ASSERT_EQ(1u, persons[1]->getDrugGivingDegree());   // 2 listed
	ASSERT_EQ(0u, persons[10]->getDrugGivingDegree());  // 1 listed
	ASSERT_EQ(0u, persons[4]->getDrugReceptDegree());
	ASSERT_EQ(0u, persons[5]->getDrugReceptDegree());
	ASSERT_EQ(1u, persons[5]->getDrugGivingDegree());

	// Catalog rows keep the edge-list degrees, including the row of vertex 3
	for (unsigned int v = 1; v <= N; v++) {
		ASSERT_EQ(IN_DEGREE[v], data[v - 1].drug_inDegree) << v;
		ASSERT_EQ(OUT_DEGREE[v], data[v - 1].drug_outDegree) << v;
	}
}

TEST(ERGMTests, testArrivingPersonDegreeTargets) {
	// Arriving persons are created from catalog rows (PersonCreator::create_persons,
	// earlyCareerOnly = true) with HCPerson(id, data): their degree targets are the
	// edge-list degrees written to the rows by construct_ergm_network.
	init_parameters();
	std::vector<HCPersonData> data;
	loadPersonData(CATALOG, data, "ERGM");
	PWIDEdgeList edges;
	load_pwid_edge_data(EDGES, edges);

	NetworkPtr<HCPerson> network = std::make_shared<Network<HCPerson>>(true);
	auto persons = make_persons(data, network);
	construct_ergm_network(persons, data, edges, network, add_edge(network));

	for (unsigned int v = 1; v <= N; v++) {
		HCPerson arrival(1000 + v, data[v - 1]);
		ASSERT_EQ(IN_DEGREE[v], arrival.getDrugReceptDegree()) << v;
		ASSERT_EQ(OUT_DEGREE[v], arrival.getDrugGivingDegree()) << v;
	}
}
