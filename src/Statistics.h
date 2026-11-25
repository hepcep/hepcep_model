/*
 * Statistics.h
 */

#ifndef SRC_STATISTICS_H_
#define SRC_STATISTICS_H_

#include <vector>

#include "AggregateStats.h"
#include "FileOut.h"
#include "LogType.h"
#include "Filter.h"

namespace hepcep {

struct LogEvent {
    double tick;
    LogType type;
    unsigned int person;
    std::string other;
};

struct EventCounts {

  unsigned int activations_daily, cured_daily, aggregate_posttreat,
        losses_daily, incidence_daily, incidence_daily_chronic, treatment_recruited_daily,
        aggregate_courses, opioid_treatment_recruited_daily;

  void reset();
  void writeHeader(FileOut& out);
  void write(FileOut& out);

};

class HCPerson;

struct MeanStats {
    double age, career, daily_inj, in_deg,
        out_deg, sharing, transmissibility, viral_load;
    unsigned int count;
    unsigned int count_trans;

    void increment(std::shared_ptr<HCPerson> person);
    void calcMean();
    void reset();
    void write(FileOut& out);
    void writeHeader(FileOut& out);
};


class Statistics {

private:
    static Statistics* instance_;
    std::map<std::string, AggregateStats> stats;
    std::vector<std::string> metrics;
    std::vector<LogEvent> log_events;
    MeanStats means;
    EventCounts event_counts;
    FileOut out, events_out, personsOut, needle_sharing_out;
    bool burninMode;
    std::shared_ptr<Filter<LogType>> filter_;
    int run_number_;
    
    std::map<unsigned int, unsigned int> needle_sharing_map; // map of needle sharing episodes by zip code

    Statistics(const std::string& fname, const std::string& events_fname,
    		const std::string& personsFilename, const std::string& needle_sharing_filename,
            std::map<unsigned int,ZonePtr> zoneMap, std::shared_ptr<Filter<LogType>>& filter,
            int run_number, bool group_metrics);

    void calculatePrevalence(std::map<std::string, double>& prevalences);
    void writeEvents();

public:
    static Statistics* instance();
    // group_metrics: also write stats stratified by gender, HCV state, race, age decade,
    // age group, area type and syringe source (parameter stats.group.metrics).
    static void init(const std::string& fname, const std::string& events_fname,
    		const std::string& personsFilename, const std::string& needle_sharing_filename,
            std::map<unsigned int,ZonePtr> zoneMap,
            std::shared_ptr<Filter<LogType>>& filter, int run_number,
            bool group_metrics = false);
    virtual ~Statistics();

    void logStatusChange(LogType logType, PersonPtr person, const std::string& msg);
    void logStatusChange(LogType logType, HCPerson* person, const std::string& msg);

    // network_edges: number of directed edges in the PWID network at the time of recording,
    // written as the last stats column.
    void recordStats(double tick, int run, std::map<unsigned int, std::shared_ptr<HCPerson>>& persons,
            unsigned int network_edges);
    void close();
    void setBurninMode(bool mode);
    
    void recordNeedleSharing(unsigned int zipCode);

    int getDailyLosses();

    void logPerson(PersonPtr person);

};

} /* namespace seir */


#endif /* SRC_STATISTICS_H_ */

