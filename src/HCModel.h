/*
 * HCModel.h
 *
 *  Created on: Nov 27, 2017
 *      Author: nick
 */

#ifndef SRC_HCMODEL_H_
#define SRC_HCMODEL_H_

#include <unordered_map>

#include "chi_sim/AbstractModel.h"

#include "HCPerson.h"
#include "Zone.h"
#include "EnrollmentMethod.h"
#include "Network.h"
#include "Edge.h"
#include "network_utils.h"
#include "PersonCreator.h"
#include "PersonDataLoader.h"
#include "NetworkSnapshot.h"

namespace hepcep {

using AbsModelT = chi_sim::AbstractModel<HCPerson, HCPlace, HCPersonData>;

class HCModel: public AbsModelT {

private:
	int run;

	std::shared_ptr<PersonCreator> personCreator;

	double netInflow;

protected:
	NetworkPtr<HCPerson> network;
	NetworkSnapshotWriterPtr network_snapshot_writer;

	// PersonData vector used for generating new HCPerson instances.
	std::vector<HCPersonData> personData;

	// ERGM PWID edge list, in file order (ERGM input only)
	PWIDEdgeList pwid_edge_data;

	std::map<unsigned int,ZonePtr> zoneMap;
	std::unordered_map<unsigned int, std::unordered_map<unsigned int,double>> zoneDistanceMap;
	std::map<unsigned int, std::vector<PersonPtr>> effectiveZonePopulation;

	std::map<EnrollmentMethod, double> treatmentEnrollmentProb;
	std::map<EnrollmentMethod, double> treatmentEnrollmentResidual;

    std::map<DrugName, double> opioidTreatmentEnrollmentProb;
    std::map<DrugName, double> opioidTreatmentEnrollmentResidual;
    
	int totalIDUPopulation = 0;

	double interactionHomeCutoff;
	double interactionRateDrugSites;
	double interactionRateExzone;
	double interactionRateConst;
	double treatmentEnrollPerPY;
	double reduced_treatmentEnrollPerPY;
    double opioidTreatmentEnrollPerPY;
	double linkingTimeWindow;
	double homophily;
    double burnInDays;

	// not used in initial version
	void nextActSelected(PersonPtr& person, chi_sim::NextPlace<HCPlace>& next_act) override {
	}

	/**
	 * Create a person from the specified parameters.
	 *
	 * @param index the index of the start of the block of data for this Person
	 */
	// not used in initial version
	PersonPtr createPerson(unsigned int p_id, HCPersonData& data) override {
		return std::shared_ptr<HCPerson>();
	}

	/**
	 * Update the state of the specified person with the data in data.
	 *
	 * @param index the index of the start of the block of data for this Person
	 */
	// not used in initial version
	virtual void updatePerson(PersonPtr& person, HCPersonData& data) override {
	}

	void generateArrivingPersons();
	void burnInControl();
	void burnInEnd();
	void construct_network_from_ergm_data();
	void performInitialLinking();
	void performLinking();
	double interactionRate(const ZonePtr& zone1, const ZonePtr& zone2);
	void zoneCensus();
	void linkZones(const ZonePtr& zone1, const ZonePtr& zone2);
	void tryConnect(const PersonPtr& person1, const PersonPtr& person2);
	void connect(const PersonPtr& person1, const PersonPtr& person2);
	void daa_treatment();
	void daa_treatment_all_PWID();
    void opioid_treatment();
	void treatment_selection_infected_only(EnrollmentMethod mthd, std::vector<PersonPtr>& candidates,
			std::vector<PersonPtr>& enrolled, double enrollmentTarget);
	void treatment_selection_all_PWID(EnrollmentMethod mthd, std::vector<PersonPtr>& candidates,
			std::vector<PersonPtr>& enrolled, double enrollmentTarget);
            
    void opioidTreatmentSelection(DrugName drug, std::vector<PersonPtr>& candidates,
			std::vector<PersonPtr>& enrolled, double enrollmentTarget);

public:
	HCModel(repast::Properties& props, MPI_Datatype mpi_person_type);
	virtual ~HCModel();

	void atEnd();
	void step();


};

// random generator function used in std lib functions that need a random generator
int myrandom (int i);

} /* namespace hepcep */

#endif /* SRC_HCMODEL_H_ */
