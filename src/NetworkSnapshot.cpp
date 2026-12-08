/*
 * NetworkSnapshot.cpp
 */

#include <algorithm>
#include <iomanip>
#include <stdexcept>
#include <tuple>

#include "boost/algorithm/string.hpp"
#include "boost/tokenizer.hpp"

#include "NetworkSnapshot.h"

namespace hepcep {

NetworkSnapshotWriter::NetworkSnapshotWriter(const std::string& edges_fname, const std::string& nodes_fname) :
		edges_out(edges_fname), nodes_out(nodes_fname) {
	if (!edges_out) {
		throw std::runtime_error("Unable to open network snapshot file " + edges_fname);
	}
	if (!nodes_out) {
		throw std::runtime_error("Unable to open network snapshot file " + nodes_fname);
	}
	edges_out << "tick,source,target,ends_at\n";
	nodes_out << "tick,id,age,hcv_state\n";
	edges_out << std::fixed << std::setprecision(4);
	nodes_out << std::fixed << std::setprecision(4);
	edges_out.flush();
	nodes_out.flush();
}

NetworkSnapshotWriter::~NetworkSnapshotWriter() {
	close();
}

void NetworkSnapshotWriter::write(int tick, NetworkPtr<HCPerson> network) {
	std::vector<std::tuple<unsigned int, unsigned int, double>> edges;
	edges.reserve(network->edgeCount());
	for (auto iter = network->edgesBegin(); iter != network->edgesEnd(); ++iter) {
		edges.emplace_back((*iter)->v1()->id(), (*iter)->v2()->id(), (*iter)->getAttribute("ends_at"));
	}
	std::sort(edges.begin(), edges.end());
	for (auto& edge : edges) {
		edges_out << tick << "," << std::get<0>(edge) << "," << std::get<1>(edge) << ","
				<< std::get<2>(edge) << "\n";
	}

	std::vector<PersonPtr> persons;
	persons.reserve(network->vertexCount());
	for (auto iter = network->verticesBegin(); iter != network->verticesEnd(); ++iter) {
		persons.push_back(*iter);
	}
	std::sort(persons.begin(), persons.end(),
			[](const PersonPtr& a, const PersonPtr& b) { return a->id() < b->id(); });
	for (auto& person : persons) {
		nodes_out << tick << "," << person->id() << "," << person->getAge() << ","
				<< person->getHCVState() << "\n";
	}

	edges_out.flush();
	nodes_out.flush();
}

void NetworkSnapshotWriter::close() {
	if (edges_out.is_open()) edges_out.close();
	if (nodes_out.is_open()) nodes_out.close();
}

std::vector<int> parse_snapshot_ticks(const std::string& value) {
	std::vector<int> ticks;
	boost::char_separator<char> sep(",");
	boost::tokenizer<boost::char_separator<char>> tok(value, sep);
	for (auto item : tok) {
		boost::trim(item);
		if (item.empty()) continue;
		size_t pos = 0;
		int tick = -1;
		try {
			tick = std::stoi(item, &pos);
		} catch (const std::exception&) {
			pos = 0;
		}
		if (pos != item.size() || tick < 0) {
			throw std::invalid_argument("Invalid network snapshot tick '" + item + "'");
		}
		ticks.push_back(tick);
	}
	return ticks;
}

WriteNetworkSnapshot::WriteNetworkSnapshot(NetworkSnapshotWriterPtr writer, NetworkPtr<HCPerson> network, int tick) :
		writer_(writer), network_(network), tick_(tick) {}

void WriteNetworkSnapshot::operator()() {
	writer_->write(tick_, network_);
}

} /* namespace hepcep */
