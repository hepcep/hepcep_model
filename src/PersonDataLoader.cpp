/*
 * PersonCreator.cpp
 *
 *  
 */

#include <cmath>
#include <stdexcept>
#include <string>

#include "repast_hpc/RepastProcess.h"

#include "chi_sim/Parameters.h"

#include "parameters_constants.h"
#include "PersonDataLoader.h"
#include "SVReader.h"

namespace hepcep {

const int AGE_IDX = 0;				// Age (String)
const int AGE_STARTED_IDX = 1;		// Age started year (float double)
const int GENDER_IDX = 2;			// Gender : MALE | FEMALE (String)
const int RACE_IDX = 3;				// Race  (String)
const int SYRINGE_SOURCE_IDX = 4;	// Syringe Source (String)
const int ZIP_IDX = 5;				// Initial zip code (String) since some are not all numeric
const int HCV_STATE_IDX = 6;		// HCV State (String)  susceptible, exposed, infectiousacute, recovered, cured, chronic, unknown, ABPOS
const int DRUG_REC_DEG_IDX = 7;		// Network drug recept (in) degree (int)
const int DRUG_GIV_DEG_IDX = 8;		// Network drug giving (out) degree (int)
const int INJECT_INTENS_IDX = 9;	// Injection intensity (float double)
const int FRAC_REC_SHAR_IDX = 10;	// Fraction recept sharing (float double)

const int ERGM_VERTEX_NAME_IDX = 11; // Vertex name in ERGM network loading

double parse_numeric_field(const std::string& value, const std::string& filename,
		int line_number, const std::string& column) {
	std::size_t end = 0;
	double result = 0;
	bool ok = true;
	try {
		result = std::stod(value, &end);
	}
	catch (std::exception& e) {
		ok = false;
	}
	if (ok) {
		// Only trailing whitespace may follow the number
		ok = value.find_first_not_of(" \t\r\n", end) == std::string::npos;
	}
	if (!ok) {
		throw std::runtime_error("Non-numeric value '" + value + "' in column " + column +
				" of file " + filename + " at line " + std::to_string(line_number));
	}
	return result;
}

void loadPersonData(const string& filename, std::vector<HCPersonData> & personData, const std::string& pwid_data_type) {
	SVReader reader(filename, ',');
	vector<std::string> line;
	int line_number = 1;  // header

	std::cout << "PWID file: " << filename << std::endl;
	std::cout << "PWID input data type: " << pwid_data_type << std::endl;

	// Determines if person is early career
	double maturityThreshold = chi_sim::Parameters::instance()->getDoubleParameter(MATURITY_THRESHOLD);

	// Header
	// Age, Age_Started, Gender, Race, SyringeSource, Zip, HCV	Drug_in_degree,
	// 	Drug_out_degree, Daily_injection_intensity, Fraction_recept_sharing

	// skip header
	reader.next(line);

	while (reader.next(line)) {
		line_number++;
		HCPersonData data;

		data.age = std::stod(line[AGE_IDX]);
		data.ageStarted = std::stod(line[AGE_STARTED_IDX]);
		data.gender = line[GENDER_IDX];
		data.race = line[RACE_IDX];
		data.syringeSource = line[SYRINGE_SOURCE_IDX];
		data.zipCode = std::stoul(line[ZIP_IDX]);
		data.hcvState = HCVState::valueOf(line[HCV_STATE_IDX]);

		data.drug_inDegree = std::stoul(line[DRUG_REC_DEG_IDX]);
		data.drug_outDegree = std::stoul(line[DRUG_GIV_DEG_IDX]);
		
		
		// Average injections per day. The ERGM catalog must be the prepared
		// catalog (data/prepare_ergm_catalog.R), in which the frequency category
		// is converted to a number; a category text stops the run.
		data.injectionIntensity = parse_numeric_field(line[INJECT_INTENS_IDX], filename,
				line_number, "Daily_injection_intensity");

		if (pwid_data_type == "CNEP+"){
			data.ergm_vertex_name = 0;  // not used
		}
		else {  // ERGM input data type
			data.ergm_vertex_name = std::stoul(line[ERGM_VERTEX_NAME_IDX]);
		}
		data.fractionReceptSharing = std::stod(line[FRAC_REC_SHAR_IDX]);

		data.early_career = (data.age - data.ageStarted) < maturityThreshold;

		personData.push_back(data);
	}
}

/**
 * Load a list of PWID network edge data. Each row starts with a unique source person "V1"
 * followed by a variable number of "V2" target persons for which network edges should be
 * created.  V1 and V2 ID integers match the HCPersonData.ergm_vertex_name
 */
void load_pwid_edge_data(const std::string& filename, PWIDEdgeList & edge_data) {

	SVReader reader(filename, ',');
	std::vector<std::string> line;

	// Header
	reader.next(line);

	// Each row represents a unique mapping of person V1 to persons V2_1, V2_2, ...etc
	// The first element is the person vertex ID matching HCPersonData.ergm_vertex_name.
	// Rows and targets are kept in file order.
	int line_number = 1;
	while (reader.next(line)) {
		line_number++;
		std::vector<unsigned int> ids;
		for (std::size_t i = 0; i < line.size(); i++) {
			double value = parse_numeric_field(line[i], filename, line_number,
					"position " + std::to_string(i + 1));
			if (value < 1 || value != std::floor(value)) {
				throw std::runtime_error("Invalid vertex ID '" + line[i] + "' in file " +
						filename + " at line " + std::to_string(line_number));
			}
			ids.push_back(static_cast<unsigned int>(value));
		}
		if (ids.empty()) continue;

		std::vector<unsigned int> target_vertex_ids(ids.begin() + 1, ids.end());
		edge_data.emplace_back(ids[0], target_vertex_ids);
	}
}


}
