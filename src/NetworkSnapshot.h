/*
 * NetworkSnapshot.h
 *
 * CSV snapshots of the PWID network: one edge file and one node file, with
 * one block of rows per snapshot tick. The writer reads model state only and
 * draws no random numbers.
 */

#ifndef SRC_NETWORKSNAPSHOT_H_
#define SRC_NETWORKSNAPSHOT_H_

#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include "repast_hpc/Schedule.h"

#include "HCPerson.h"
#include "Network.h"

namespace hepcep {

/**
 * Writes network_edges.csv (tick,source,target,ends_at; one row per directed
 * edge, sorted by source then target) and network_nodes.csv
 * (tick,id,age,hcv_state; one row per network vertex, sorted by id).
 */
class NetworkSnapshotWriter {

private:
	std::ofstream edges_out;
	std::ofstream nodes_out;

public:
	NetworkSnapshotWriter(const std::string& edges_fname, const std::string& nodes_fname);
	virtual ~NetworkSnapshotWriter();

	/**
	 * Append the current network under the tick label. Both files are
	 * flushed after the write.
	 */
	void write(int tick, NetworkPtr<HCPerson> network);
	void close();
};

using NetworkSnapshotWriterPtr = std::shared_ptr<NetworkSnapshotWriter>;

/**
 * Parse a comma-separated list of snapshot ticks (whitespace around items is
 * ignored). Each item must be a non-negative integer.
 */
std::vector<int> parse_snapshot_ticks(const std::string& value);

/**
 * Schedule functor that writes a snapshot under a fixed tick label.
 */
class WriteNetworkSnapshot : public repast::Functor {

private:
	NetworkSnapshotWriterPtr writer_;
	NetworkPtr<HCPerson> network_;
	int tick_;

public:
	WriteNetworkSnapshot(NetworkSnapshotWriterPtr writer, NetworkPtr<HCPerson> network, int tick);
	virtual ~WriteNetworkSnapshot() {}
	void operator()();
};

} /* namespace hepcep */

#endif /* SRC_NETWORKSNAPSHOT_H_ */
