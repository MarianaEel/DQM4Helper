#pragma once
#include "flat_source.hpp"
#include "publisher.hpp"
namespace dqm4::internal {
// Source-side adapter. Only accepts frames delivered by the host, with explicit
// validity for the two queries. No game process access or writes.
class RetailBridge {
    Channel channel;
    Publisher publisher;
    std::uint64_t session=0;
public:
    bool start(std::uint32_t build,std::uint64_t id) {
        if(session) stop();
        if(build!=26482399 || !publisher.active() || !channel.begin(id))return false;
        session=id;
        return true;
    }
    void stop() {
        if(!session)return;
        channel.disconnect(session);session=0;
        publisher.send(channel.read());
    }
    bool frame(const Input& meta,const flat::OverlayCamera& camera,
               std::span<const flat::OverlayMonsterInfo> actors) {
        if(!session || meta.session!=session || meta.origin!=Origin::steam)return false;
        if(!channel.publish(adapt(meta,camera,actors)))return false;
        return publisher.send(channel.read());
    }
};
}
