#ifndef REQUESTQUEUE_HPP
#define REQUESTQUEUE_HPP
#include <queue>
#include <mutex>
#include <condition_variable>
#include "BidRequest.hpp"
using namespace std;
class RequestQueue {
private:
    queue<BidRequest> q;
    mutex mtx;
    condition_variable cv;
    bool finished = false;
public:

    void push(const BidRequest& req) {
        {
            lock_guard<mutex> lock(mtx);
            q.push(req);
        }
        cv.notify_one();
    }
    bool pop(BidRequest& req) {
        unique_lock<mutex> lock(mtx);
        cv.wait(lock, [this] { return !q.empty() || finished; });

        if (q.empty() && finished) return false;

        req = q.front();
        q.pop();
        return true;
    }
    void stop() {
        {
            lock_guard<mutex> lock(mtx);
            finished = true;
        }
        cv.notify_all();
    }
};

#endif