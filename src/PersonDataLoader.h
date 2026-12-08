/*
 * PersonCreator.h
 *
 *  
 */

#ifndef SRC_PERSONDATALOADER_H_
#define SRC_PERSONDATALOADER_H_

#include <map>
#include <string>
#include <utility>
#include <vector>
#include <unordered_map>

#include "HCPerson.h"

namespace hepcep {

/**
 * ERGM PWID edge list in file order: one entry per source vertex, with the
 * target vertices of that row in file order. Vertex IDs match
 * HCPersonData.ergm_vertex_name.
 */
using PWIDEdgeList = std::vector<std::pair<unsigned int, std::vector<unsigned int>>>;

/**
 * Load person data from the specified file. Daily_injection_intensity must be
 * numeric for both input types; a non-numeric value throws std::runtime_error
 * with the file name and line number.
 */
void loadPersonData(const std::string& filename, std::vector<HCPersonData> & personData, const std::string& pwid_data_type);

/**
 * Load the ERGM PWID edge list. A malformed vertex ID throws std::runtime_error
 * with the file name and line number.
 */
void load_pwid_edge_data(const std::string& filename, PWIDEdgeList & edge_data);

/**
 * Parse a double from a field that must hold only a number (leading and trailing
 * whitespace allowed). Throws std::runtime_error naming the file, line and column.
 */
double parse_numeric_field(const std::string& value, const std::string& filename,
		int line_number, const std::string& column);

}

#endif /* SRC_PERSONDATALOADER_H_ */
