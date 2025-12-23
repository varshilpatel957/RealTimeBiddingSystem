#ifndef AUCTIONEER_HPP
#define AUCTIONEER_HPP
#include <map>
#include <vector>
#include <deque>
#include <mutex>
#include <algorithm>
#include "BidRequest.hpp"
using namespace std;
struct AuctionResult {
    int reqId;
    int winnerId;
    double winningBid;
    double highestBid;
    string category;
};
class Auctioneer {
private:
    map<AdCategory, multimap<double, AdCampaign, greater<double>>> inventory;    
    deque<AuctionResult> lastWins;
    mutable mutex engMtx;

public:
    void addCampaign(AdCampaign c) {
        lock_guard<mutex> lock(engMtx);
        inventory[c.targetCategory].insert({c.maxBidCPM, c});
    }
    bool runAuction(const BidRequest& req, AuctionResult& result) {
        lock_guard<mutex> lock(engMtx);

        auto& campaigns = inventory[req.category];
        if (campaigns.empty()) return false;
        auto winnerIt = campaigns.begin();
        AdCampaign& winner = winnerIt->second;
        double clearingPrice = 0.01;
        auto secondIt = next(winnerIt);
        
        if (secondIt != campaigns.end()) {
            clearingPrice = secondIt->first + 0.01;
        } else {
  
            clearingPrice = winner.maxBidCPM * 0.1; 
        }


        winner.budget--; 
        
        result = {req.id, winner.advertiserId, clearingPrice, winner.maxBidCPM, req.getCategoryStr()};
        

        lastWins.push_front(result);
        if (lastWins.size() > 5) lastWins.pop_back();

        if (winner.budget <= 0) {
            campaigns.erase(winnerIt);
        }

        return true;
    }
    vector<AuctionResult> getLastWins() {
        lock_guard<mutex> lock(engMtx);
        return vector<AuctionResult>(lastWins.begin(), lastWins.end());
    }
    void getDepthSnapshot(AdCategory cat, vector<pair<double, int>>& topBids) {
        lock_guard<mutex> lock(engMtx);
        int count = 0;
        for (const auto& entry : inventory[cat]) {
            topBids.push_back({entry.first, entry.second.budget});
            if (++count >= 3) break;
        }
    }
    
    int getTotalCampaigns() {
        lock_guard<mutex> lock(engMtx);
        int total = 0;
        for (auto& pair : inventory) total += pair.second.size();
        return total;
    }
};

#endif