#ifndef BIDREQUEST_HPP
#define BIDREQUEST_HPP
#include <string>
#include <iostream>
using namespace std;
enum class AdCategory {
    NEWS,
    SPORTS,
    TECH,
    FINANCE
};
struct BidRequest {
    int id;
    AdCategory category;
    string country;
    string getCategoryStr() const {
        switch(category) {
            case AdCategory::NEWS: return "NEWS";
            case AdCategory::SPORTS: return "SPORTS";
            case AdCategory::TECH: return "TECH";
            case AdCategory::FINANCE: return "FINANCE";
            default: return "UNKNOWN";
        }
    }
};
struct AdCampaign {
    int advertiserId;
    AdCategory targetCategory;
    double maxBidCPM; 
    int budget;    
    AdCampaign(int id, AdCategory cat, double bid, int bud)
        : advertiserId(id), targetCategory(cat), maxBidCPM(bid), budget(bud) {}
};

#endif