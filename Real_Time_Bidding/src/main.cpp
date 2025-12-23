#include <iostream>
#include <thread>
#include <vector>
#include <atomic>
#include <random>
#include <chrono>
#include <iomanip>
#include <fstream>
#include <windows.h>
#include "../include/BidRequest.hpp"
#include "../include/Auctioneer.hpp"
#include "../include/RequestQueue.hpp"
using namespace std;
Auctioneer auctioneer;
RequestQueue requestQueue;
atomic<bool> isRunning{true};
atomic<int> auctionsProcessed{0};
atomic<long long> totalLatencyNs{0};
vector<long long> latency_history;
void pinThreadToCore(int coreId) {
    HANDLE threadHandle = GetCurrentThread();
    DWORD_PTR mask = (1ULL << coreId);
    DWORD_PTR result = SetThreadAffinityMask(threadHandle, mask);    
    if (result == 0) {
        cerr << "Failed to pin thread to core " << coreId << " (Error: " << GetLastError() << ")" << endl;
    } else {
        SetThreadPriority(threadHandle, THREAD_PRIORITY_HIGHEST); 
    }
}
void simulateWebTraffic() {
    pinThreadToCore(0);
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> catDist(0, 3);
    int reqId = 1;
    for (int i = 0; i < 50; ++i) {
        auctioneer.addCampaign(AdCampaign(100+i, AdCategory::TECH, 5.0 + (i%10), 1000));
        auctioneer.addCampaign(AdCampaign(200+i, AdCategory::SPORTS, 2.0 + (i%5), 1000));
        auctioneer.addCampaign(AdCampaign(300+i, AdCategory::FINANCE, 8.0 + (i%12), 500));
    }
    while (isRunning) {
        BidRequest req;
        req.id = reqId++;
        req.category = static_cast<AdCategory>(catDist(gen));
        req.country = "US";
        requestQueue.push(req);
        this_thread::sleep_for(chrono::milliseconds(rand() % 10 + 1));
    }
    requestQueue.stop();
}

void runExchange() {
    pinThreadToCore(1);
    BidRequest req;
    while (true) {
        bool active = requestQueue.pop(req);
        if (!active) break;

        auto start = chrono::high_resolution_clock::now();
        
        AuctionResult result;
        bool match = auctioneer.runAuction(req, result);
        
        auto end = chrono::high_resolution_clock::now();
        auto lat = chrono::duration_cast<chrono::nanoseconds>(end - start).count();

        if (match) {
            auctionsProcessed++;
            totalLatencyNs += lat;
            latency_history.push_back(lat);
        }
    }
}
void displayDashboard() {
    cout << "\033[2J\033[1;1H";

    while (isRunning) {
        this_thread::sleep_for(chrono::milliseconds(500));
        cout << "\033[2J\033[1;1H";

        long long count = auctionsProcessed.load();
        long long lat = totalLatencyNs.load();
        double avgLat = (count > 0) ? (double)lat / count : 0.0;

        vector<long long> sortedLat = latency_history;
        long long p99Lat = 0;
        if (!sortedLat.empty()) {
            sort(sortedLat.begin(), sortedLat.end());
            size_t idx = sortedLat.size() * 0.99;
            p99Lat = sortedLat[idx];
        }

        cout << "================================================" << endl;
        cout << "   RTB AD EXCHANGE SIMULATOR           " << endl;
        cout << "================================================" << endl;
        cout << " Requests Processed : " << count << endl;
        cout << " Avg Match Latency  : " << avgLat << " ns" << endl;
        cout << " P99 (Tail) Latency : " << p99Lat << " ns" << endl;
        cout << " Active Campaigns   : " << auctioneer.getTotalCampaigns() << endl;
        cout << "------------------------------------------------" << endl;

        vector<pair<double, int>> topTech;
        auctioneer.getDepthSnapshot(AdCategory::TECH, topTech);

        cout << " [MARKET DEPTH: TECH ADS]" << endl;
        if (topTech.empty()) {
            cout << "   (No active campaigns)" << endl;
        }
        for (auto& p : topTech) {
            cout << "   Bid $" << fixed << setprecision(2) << p.first
                 << " CPM  | Budget: " << p.second << endl;
        }
        cout << "------------------------------------------------" << endl;
        cout << " LAST 5 WINNING BIDS:" << endl;
        auto wins = auctioneer.getLastWins();
        for (const auto& w : wins) {
            cout << "   Req #" << w.reqId << " [" << w.category << "] -> Winner "
                 << w.winnerId << " paid $" << w.winningBid << endl;
        }
        cout << "================================================" << endl;
        cout << " Press [ENTER] to stop simulation..." << endl;
    }
}
void saveLatenciesToCSV() {
    ofstream file("latencies.csv");
    file << "Order_ID,Latency_Microseconds\n";
    for (size_t i = 0; i < latency_history.size(); ++i) {
        file << i << "," << latency_history[i] << "\n";
    }
    file.close();
    cout << "Latencies saved to latencies.csv" << endl;
}

int main() {
    cout << "Starting threads..." << endl;
    
    thread producer(simulateWebTraffic);
    thread consumer(runExchange);
    thread dashboard(displayDashboard);

    cin.get();

    isRunning = false;
    requestQueue.stop();
    
    producer.join();
    consumer.join();
    dashboard.join();
    saveLatenciesToCSV();
    cout << "Simulation stopped." << endl;
    return 0;
}