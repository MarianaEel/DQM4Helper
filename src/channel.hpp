#pragma once
#include "../include/dqm4/v1.hpp"
#include <mutex>
#include <algorithm>
namespace dqm4::internal {
using namespace dqm4::v1;
class Channel final : public Reader {
    mutable std::mutex lock_;
    std::uint64_t session_=0, sequence_=0;
    Clock::time_point received_{};
    Status status_=Status::waiting;
    std::shared_ptr<const Snapshot> latest_;
public:
    bool begin(std::uint64_t session) {
        std::lock_guard guard(lock_);
        if(session<=session_) return false;
        session_=session; sequence_=0;
        status_=Status::waiting; latest_.reset();
        return true;
    }
    void disconnect(std::uint64_t session) {
        std::lock_guard guard(lock_);
        if(session!=session_) return;
        status_=Status::disconnected; latest_.reset();
    }
    bool publish(Snapshot s, Clock::time_point now=Clock::now()) {
        if(!s.session || !s.sequence) return false;
        if(!s.inField) s.visible.clear();
        std::erase_if(s.visible,[](const Actor& a){
            return !(a.x>=0 && a.x<=1 && a.y>=0 && a.y<=1);
        });
        for(auto& item:s.inventory) {
            auto& st=item.second;
            if(st.owned && *st.owned<0) st.owned.reset();
            if(st.owned.value_or(0)>0 && (st.record==Record::seen || st.record==Record::unseen)) st={};
        }
        auto next=std::make_shared<const Snapshot>(std::move(s));
        std::lock_guard guard(lock_);
        if(next->session!=session_ || next->sequence<=sequence_ || status_==Status::disconnected) return false;
        latest_=std::move(next); sequence_=latest_->sequence; received_=now; status_=Status::ready;
        return true;
    }
    Reading at(Clock::time_point now) const {
        std::lock_guard guard(lock_);
        if(!latest_) return {status_,nullptr};
        auto age=std::chrono::duration_cast<std::chrono::milliseconds>(now-received_);
        if(age>=std::chrono::seconds(2)) return {Status::stale,nullptr,age};
        return {Status::ready,latest_,std::max(age,std::chrono::milliseconds{0})};
    }
    Reading read() const override { return at(Clock::now()); }
};
}
