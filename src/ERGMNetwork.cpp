/*
 * ERGMNetwork.cpp
 *
 * Construction of the initial PWID network from the ERGM edge list.
 */

#include <unordered_map>

#include "ERGMNetwork.h"

namespace hepcep {

ERGMNetworkCounts construct_ergm_network(const std::map<unsigned int, PersonPtr>& persons,
		std::vector<HCPersonData>& personData, const PWIDEdgeList& edge_data,
		NetworkPtr<HCPerson> network, const ConnectFunction& connect) {

	ERGMNetworkCounts counts;

	// ERGM vertex ID -> person, for the persons that were activated
	std::unordered_map<unsigned int, PersonPtr> vertex_person;
	for (auto const& entry : persons) {
		vertex_person[entry.second->get_ergm_vertex_name()] = entry.second;
	}

	// Edge-list degrees of every vertex
	std::unordered_map<unsigned int, unsigned int> in_degree;
	std::unordered_map<unsigned int, unsigned int> out_degree;

	for (auto const& row : edge_data) {
		unsigned int source_id = row.first;
		auto source = vertex_person.find(source_id);

		for (unsigned int target_id : row.second) {
			counts.edges_listed++;
			out_degree[source_id]++;
			in_degree[target_id]++;

			auto target = vertex_person.find(target_id);
			if (source == vertex_person.end() || target == vertex_person.end()) {
				counts.edges_skipped++;
				continue;
			}
			connect(source->second, target->second);
			counts.edges_created++;
		}
	}

	// Catalog rows: edge-list degrees (degree targets of arriving persons)
	for (auto& data : personData) {
		auto in = in_degree.find(data.ergm_vertex_name);
		auto out = out_degree.find(data.ergm_vertex_name);
		data.drug_inDegree = in == in_degree.end() ? 0 : in->second;
		data.drug_outDegree = out == out_degree.end() ? 0 : out->second;
	}

	// Persons: realized degrees
	for (auto const& entry : persons) {
		const PersonPtr& person = entry.second;
		person->setDrugReceptDegree(network->inEdgeCount(person));
		person->setDrugGivingDegree(network->outEdgeCount(person));
	}

	return counts;
}

} // namespace hepcep
