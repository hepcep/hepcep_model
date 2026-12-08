/*
 * PersonCreator.h
 *
 *  
 */

#ifndef SRC_PERSONCREATOR_H_
#define SRC_PERSONCREATOR_H_

#include <map>
#include <string>

#include "HCPerson.h"

namespace hepcep {

class PersonCreator {

protected:
	bool burnInMode = false;
	double burnInDays = 0;
	double probInfectedNewArriving;
	unsigned int id_counter;

public:

	PersonCreator(unsigned int starting_id);
	
  virtual ~PersonCreator();
	
	/**
	 * Create Persons from the specified file, placing them in the specified map.
	 */
	void create_persons(std::map<unsigned int, PersonPtr>& persons,
			std::vector<HCPersonData> & personData, std::map<unsigned int,ZonePtr>& zoneMap,
			NetworkPtr<HCPerson> network, unsigned int person_count, bool earlyCareerOnly);

	/**
	 * Create one person per row of personData, in file order. Persons are not
	 * written to the agents log here; the caller logs them after the ERGM network
	 * is built (finding D38). Returns the number of rows whose person was not
	 * activated.
	 */
	unsigned int create_persons_from_ergm_data(std::map<unsigned int, PersonPtr>& persons,
		std::vector<HCPersonData> & personData, std::map<unsigned int,ZonePtr>& zoneMap,
		NetworkPtr<HCPerson> network);

	/**
	 * Create a single person. Returns false if the person was not activated (the
	 * person is then not added). log_person = false skips the agents log entry.
	 */
	bool create_person_from_data(std::map<unsigned int, PersonPtr>& persons,
		HCPersonData & data, std::map<unsigned int,ZonePtr>& zoneMap,
		NetworkPtr<HCPerson> network, bool earlyCareerOnly, bool log_person = true);

	void setBurnInPeriod(bool burnInMode, double burnInPeriod);

};

} // namespace hepcep

#endif /* SRC_PERSONCREATOR_H_ */
