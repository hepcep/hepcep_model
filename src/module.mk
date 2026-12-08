SRC = HCPlace.cpp \
	HCPerson.cpp \
	HCModel.cpp \
	NetworkBuilder.cpp \
	PersonCreator.cpp \
	PersonDataLoader.cpp \
	ERGMNetwork.cpp \
	NetworkSnapshot.cpp \
	Statistics.cpp \
	SVReader.cpp \
	Zone.cpp \
	ZoneLoader.cpp \
	network_utils.cpp \
	Immunology.cpp \
	APK_Immunology.cpp \
	Event.cpp \
	EndRelationshipFunctor.cpp \
	EndTreatmentFunctor.cpp \
	EndHarmReductionFunctor.cpp \
	HCVState.cpp \
	AggregateStats.cpp \
	Gender.cpp \
	Race.cpp \
	HarmReduction.cpp \
	AgeDecade.cpp \
	AgeGroup.cpp \
	AreaType.cpp \
	LogType.cpp \
	FileOut.cpp \
	Distributions.cpp \
	EnrollmentMethod.cpp \
	gml.cpp \
	serialize.cpp \
	run.cpp \
	OpioidTreatment.cpp \
	OpioidTreatmentDrug.cpp \
	OpioidContinueTreatmentEvent.cpp \
	ViralKinetics.cpp \
	VKProfile.cpp \
	VK_Immunology.cpp
	
model_src += $(SRC)
