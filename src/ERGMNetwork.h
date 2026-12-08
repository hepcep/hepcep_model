/*
 * ERGMNetwork.h
 *
 * Construction of the initial PWID network from the ERGM edge list.
 */

#ifndef SRC_ERGMNETWORK_H_
#define SRC_ERGMNETWORK_H_

#include <functional>
#include <map>
#include <vector>

#include "HCPerson.h"
#include "Network.h"
#include "PersonDataLoader.h"

namespace hepcep {

struct ERGMNetworkCounts {
	unsigned int edges_listed = 0;   // edges in the edge list
	unsigned int edges_created = 0;  // edges passed to connect
	unsigned int edges_skipped = 0;  // edges with a person that was not activated
};

using ConnectFunction = std::function<void(const PersonPtr&, const PersonPtr&)>;

/**
 * Build the initial network from the ERGM edge list.
 *
 * 1. Each listed edge source -> target is passed to connect, in edge-list order,
 *    when both persons exist (persons are looked up by ergm_vertex_name); an edge
 *    with a person that was not activated is skipped (finding D37).
 * 2. The in- and out-degree of every personData row are set to the degrees of the
 *    row's vertex in the edge list, so that persons created later from the catalog
 *    (arrivals) carry these degree targets.
 * 3. The degree targets of every person are set to the person's realized in- and
 *    out-degree in the network (equal to the edge-list degrees unless a partner was
 *    not activated).
 */
ERGMNetworkCounts construct_ergm_network(const std::map<unsigned int, PersonPtr>& persons,
		std::vector<HCPersonData>& personData, const PWIDEdgeList& edge_data,
		NetworkPtr<HCPerson> network, const ConnectFunction& connect);

} // namespace hepcep

#endif /* SRC_ERGMNETWORK_H_ */
