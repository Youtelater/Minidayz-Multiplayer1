#include "minidayz/world_visual_save.hpp"
#include "minidayz/source_flag_pole.hpp"
#include "minidayz/source_gate_codelock.hpp"
#include <array>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>

namespace minidayz::persistence {
namespace {
constexpr std::uint32_t kMagic=0x5357444du; // "MDWS" little-endian
constexpr std::uint32_t kGateVersion=8u; // gate 1527 and codelock state
constexpr std::uint32_t kFlagVersion=7u; // placed flag pole journal
constexpr std::uint32_t kVersion=6u; // exact fractional pump volume
constexpr std::uint32_t kLootVersion=5u; // source loot consumption tombstones
constexpr std::uint32_t kBedVersion=4u; // source-constructed Sprite951 bed journal
constexpr std::uint32_t kPreviousVersion=3u; // source variable0 reserve
constexpr std::uint32_t kLayerVersion=2u; // source layer
constexpr std::uint32_t kLegacyVersion=1u;
constexpr std::uint32_t kMaxChanges=100000u;
constexpr std::uint32_t kMaxConstructedBeds=256u;
constexpr std::uint32_t kMaxConstructedFlagPoles=256u;
constexpr std::uint32_t kMaxSavedGates=512u;
constexpr std::uint32_t kFnvBasis=2166136261u;
constexpr std::uint32_t kFnvPrime=16777619u;

void pack32(unsigned char* b, std::uint32_t n) noexcept {
    for (int i=0;i<4;++i) b[i]=static_cast<unsigned char>(n>>(i*8));
}
std::uint32_t unpack32(const unsigned char* b) noexcept {
    return static_cast<std::uint32_t>(b[0]) |
        (static_cast<std::uint32_t>(b[1])<<8) |
        (static_cast<std::uint32_t>(b[2])<<16) |
        (static_cast<std::uint32_t>(b[3])<<24);
}
void pack64(unsigned char* b, std::uint64_t n) noexcept {
    pack32(b,static_cast<std::uint32_t>(n));
    pack32(b+4,static_cast<std::uint32_t>(n>>32));
}
std::uint64_t unpack64(const unsigned char* b) noexcept {
    return static_cast<std::uint64_t>(unpack32(b)) |
        (static_cast<std::uint64_t>(unpack32(b+4))<<32);
}
bool write32(std::FILE* f,std::uint32_t n) noexcept {
    unsigned char bytes[4]{};
    pack32(bytes,n);
    return std::fwrite(bytes,1,sizeof(bytes),f)==sizeof(bytes);
}
bool read32(std::FILE* f,std::uint32_t& n) noexcept {
    unsigned char bytes[4]{};
    if(std::fread(bytes,1,sizeof(bytes),f)!=sizeof(bytes))return false;
    n=unpack32(bytes);
    return true;
}
std::uint32_t extend_hash(std::uint32_t hash,
                          const unsigned char* bytes,
                          std::size_t count) noexcept {
    for(std::size_t i=0;i<count;++i)
        hash=(hash^bytes[i])*kFnvPrime;
    return hash;
}
std::array<unsigned char,32> encode(const WorldSpriteState& item) noexcept {
    std::array<unsigned char,32> b{};
    pack64(b.data(),item.runtime_uid);
    pack32(b.data()+8,static_cast<std::uint32_t>(item.object) |
                        (static_cast<std::uint32_t>(item.animation)<<16));
    pack32(b.data()+12,item.frame);
    static_assert(sizeof(float)==4,"World visual save requires float32");
    std::uint32_t bits{};
    std::memcpy(&bits,&item.opacity,4);
    pack32(b.data()+16,bits);
    pack32(b.data()+20,static_cast<std::uint32_t>(item.layer) |
        (item.source_initial_loot_consumed?0x10000u:0u) |
        (static_cast<std::uint32_t>(item.source_pump_fraction)<<17));
    pack64(b.data()+24,item.source_variable_0);
    return b;
}
WorldSpriteState decode(const std::array<unsigned char,32>& b,
                        std::uint32_t version) noexcept {
    WorldSpriteState item{};
    item.runtime_uid=unpack64(b.data());
    const auto combined=unpack32(b.data()+8);
    item.object=static_cast<std::uint16_t>(combined & 0xffffu);
    item.animation=static_cast<std::uint16_t>(combined>>16);
    item.frame=unpack32(b.data()+12);
    const auto bits=unpack32(b.data()+16);
    std::memcpy(&item.opacity,&bits,4);
    item.layer=version==kLegacyVersion?0xffff:
        static_cast<std::uint16_t>(unpack32(b.data()+20));
    item.source_initial_loot_consumed=version>=kLootVersion && (unpack32(b.data()+20)&0x10000u)!=0;
    item.source_pump_fraction=version>=kVersion?static_cast<std::uint8_t>((unpack32(b.data()+20)>>17)&0xffu):0;
    item.source_variable_0=version>=kPreviousVersion?
        unpack64(b.data()+24):~std::uint64_t{0};
    return item;
}
std::array<unsigned char,24> encode_bed(const SourceConstructedBed& bed) noexcept {
    std::array<unsigned char,24> row{};
    pack64(row.data(),bed.runtime_uid);
    std::uint32_t x{},y{};
    std::memcpy(&x,&bed.x,4);
    std::memcpy(&y,&bed.y,4);
    pack32(row.data()+8,x);
    pack32(row.data()+12,y);
    pack32(row.data()+16,bed.material_variant);
    pack32(row.data()+20,bed.active?1u:0u);
    return row;
}
SourceConstructedBed decode_bed(const std::array<unsigned char,24>& row) noexcept {
    SourceConstructedBed bed{};
    bed.runtime_uid=unpack64(row.data());
    const auto xb=unpack32(row.data()+8),yb=unpack32(row.data()+12);
    std::memcpy(&bed.x,&xb,4);
    std::memcpy(&bed.y,&yb,4);
    bed.material_variant=static_cast<std::uint8_t>(unpack32(row.data()+16));
    bed.active=unpack32(row.data()+20)!=0;
    return bed;
}
std::array<unsigned char,24> encode_flag_pole(const SourceFlagPole& pole) noexcept {
    std::array<unsigned char,24> row{};
    pack64(row.data(),pole.runtime_uid);
    std::uint32_t x{},y{};
    std::memcpy(&x,&pole.x,4);
    std::memcpy(&y,&pole.y,4);
    pack32(row.data()+8,x);
    pack32(row.data()+12,y);
    pack32(row.data()+16,pole.dye);
    pack32(row.data()+20,(pole.raised?1u:0u)|(pole.active?2u:0u));
    return row;
}
SourceFlagPole decode_flag_pole(const std::array<unsigned char,24>& row) noexcept {
    SourceFlagPole pole{};
    pole.runtime_uid=unpack64(row.data());
    const auto xb=unpack32(row.data()+8),yb=unpack32(row.data()+12);
    std::memcpy(&pole.x,&xb,4);
    std::memcpy(&pole.y,&yb,4);
    pole.dye=static_cast<std::uint8_t>(unpack32(row.data()+16));
    const auto flags=unpack32(row.data()+20);
    pole.raised=(flags&1u)!=0;
    pole.active=(flags&2u)!=0;
    return pole;
}
std::array<unsigned char,96> encode_gate(const SourceGate& gate) noexcept {
    std::array<unsigned char,96> row{};
    pack64(row.data(),gate.runtime_uid);
    std::uint32_t x{},y{},battery{},opacity{};
    std::memcpy(&x,&gate.x,4);
    std::memcpy(&y,&gate.y,4);
    std::memcpy(&battery,&gate.battery,4);
    std::memcpy(&opacity,&gate.opacity,4);
    pack32(row.data()+8,x);
    pack32(row.data()+12,y);
    pack32(row.data()+16,static_cast<std::uint32_t>(gate.layer)|
        (static_cast<std::uint32_t>(gate.animation)<<16));
    pack32(row.data()+20,gate.frame);
    pack32(row.data()+24,opacity);
    pack32(row.data()+28,static_cast<std::uint32_t>(gate.lock_state));
    pack32(row.data()+32,static_cast<std::uint32_t>(gate.code));
    pack32(row.data()+36,static_cast<std::uint32_t>(gate.digital));
    pack32(row.data()+40,static_cast<std::uint32_t>(gate.window));
    pack32(row.data()+44,static_cast<std::uint32_t>(
        static_cast<std::int32_t>(gate.window_side)));
    pack32(row.data()+48,battery);
    pack32(row.data()+52,gate.guest_code);
    pack32(row.data()+56,gate.wrong);
    pack64(row.data()+60,gate.lockout_until);
    pack64(row.data()+68,gate.last_wrong);
    pack64(row.data()+76,gate.battery_timestamp);
    pack64(row.data()+84,gate.linked_solid_uid);
    pack32(row.data()+92,gate.constructed?1u:0u);
    return row;
}
SourceGate decode_gate(const std::array<unsigned char,96>& row) noexcept {
    SourceGate gate{};
    gate.runtime_uid=unpack64(row.data());
    const auto xb=unpack32(row.data()+8),yb=unpack32(row.data()+12);
    std::memcpy(&gate.x,&xb,4);
    std::memcpy(&gate.y,&yb,4);
    const auto combined=unpack32(row.data()+16);
    gate.layer=static_cast<std::uint16_t>(combined&0xffffu);
    gate.animation=static_cast<std::uint16_t>(combined>>16);
    gate.frame=unpack32(row.data()+20);
    const auto opacity=unpack32(row.data()+24);
    std::memcpy(&gate.opacity,&opacity,4);
    gate.lock_state=unpack32(row.data()+28);
    gate.code=unpack32(row.data()+32);
    gate.digital=unpack32(row.data()+36);
    gate.window=unpack32(row.data()+40);
    gate.window_side=static_cast<std::int32_t>(unpack32(row.data()+44));
    const auto battery=unpack32(row.data()+48);
    std::memcpy(&gate.battery,&battery,4);
    gate.guest_code=unpack32(row.data()+52);
    gate.wrong=static_cast<std::uint8_t>(unpack32(row.data()+56));
    gate.lockout_until=unpack64(row.data()+60);
    gate.last_wrong=unpack64(row.data()+68);
    gate.battery_timestamp=unpack64(row.data()+76);
    gate.linked_solid_uid=unpack64(row.data()+84);
    gate.constructed=unpack32(row.data()+92)!=0;
    return gate;
}
}

bool write_world_visual_state(const WorldSystem& world, std::uint8_t level,
                              const char* target,const char* temporary) noexcept {
    if (!world.generation_complete() || !target || !temporary ||
        !target[0] || !temporary[0] || std::strcmp(target,temporary)==0)
        return false;
    const auto changes=world.capture_sprite_states();
    const auto beds=world.capture_source_constructed_beds();
    const auto poles=world.capture_source_flag_poles();
    const auto gates=world.capture_source_gates();
    if(changes.size()>kMaxChanges ||
       (!world.source_static_map_locations_lazy() &&
        changes.size()>world.placement_count()) ||
       beds.size()>kMaxConstructedBeds ||
       poles.size()>kMaxConstructedFlagPoles ||
       gates.size()>kMaxSavedGates)return false;
    auto* file=std::fopen(temporary,"wb");
    if(!file)return false;
    bool ok=write32(file,kMagic) && write32(file,kGateVersion) &&
        write32(file,world.seed()) && write32(file,level) &&
        write32(file,static_cast<std::uint32_t>(changes.size())) &&
        write32(file,static_cast<std::uint32_t>(beds.size())) &&
        write32(file,static_cast<std::uint32_t>(poles.size())) &&
        write32(file,static_cast<std::uint32_t>(gates.size()));
    std::uint32_t checksum=kFnvBasis;
    for(const auto& state:changes) {
        const auto row=encode(state);
        checksum=extend_hash(checksum,row.data(),row.size());
        if(ok)ok=std::fwrite(row.data(),1,row.size(),file)==row.size();
    }
    // Original Create object951 placement survives save/load even if the
    // player dismantled it; the tombstone preserves stable native UIDs.
    for(const auto& bed:beds){
        const auto row=encode_bed(bed);
        checksum=extend_hash(checksum,row.data(),row.size());
        if(ok)ok=std::fwrite(row.data(),1,row.size(),file)==row.size();
    }
    for(const auto& pole:poles){
        const auto row=encode_flag_pole(pole);
        checksum=extend_hash(checksum,row.data(),row.size());
        if(ok)ok=std::fwrite(row.data(),1,row.size(),file)==row.size();
    }
    for(const auto& gate:gates){
        const auto row=encode_gate(gate);
        checksum=extend_hash(checksum,row.data(),row.size());
        if(ok)ok=std::fwrite(row.data(),1,row.size(),file)==row.size();
    }
    if(ok)ok=write32(file,checksum);
    if(std::fclose(file)!=0)ok=false;
    if(!ok || std::rename(temporary,target)!=0) {
        std::remove(temporary);
        return false;
    }
    return true;
}

bool read_world_visual_state(WorldSystem& world,std::uint8_t level,
                             const char* path) noexcept {
    if(!world.generation_complete() || !path || !path[0]) return false;
    auto* file=std::fopen(path,"rb");
    if(!file)return false;
    std::uint32_t magic{},version{},seed{},saved_level{},count{},bed_count{},flag_count{},gate_count{};
    bool ok=read32(file,magic)&&read32(file,version)&&
        read32(file,seed)&&read32(file,saved_level)&&read32(file,count);
    if(ok && (version==kGateVersion || version==kFlagVersion ||
              version==kVersion || version==kLootVersion ||
              version==kBedVersion))
        ok=read32(file,bed_count);
    if(ok && (version==kGateVersion || version==kFlagVersion))
        ok=read32(file,flag_count);
    if(ok && version==kGateVersion)ok=read32(file,gate_count);
    if(!ok || magic!=kMagic ||
       (version!=kGateVersion && version!=kFlagVersion &&
        version!=kVersion && version!=kLootVersion &&
        version!=kBedVersion && version!=kPreviousVersion &&
        version!=kLayerVersion && version!=kLegacyVersion) ||
       seed!=world.seed() || saved_level!=level ||
       count>kMaxChanges ||
       (!world.source_static_map_locations_lazy() &&
        count>world.placement_count()) ||
       bed_count>kMaxConstructedBeds ||
       flag_count>kMaxConstructedFlagPoles ||
       gate_count>kMaxSavedGates) {
        std::fclose(file);
        return false;
    }
    std::vector<WorldSpriteState> changes;
    changes.reserve(count);
    auto hash=kFnvBasis;
    for(std::uint32_t i=0;i<count;++i) {
        std::array<unsigned char,32> row{};
        const auto bytes=version==kLegacyVersion?20u:
            version==kLayerVersion?24u:32u;
        if(std::fread(row.data(),1,bytes,file)!=bytes) {
            ok=false;break;
        }
        if(((version>=kVersion) && (unpack32(row.data()+20)&~0x1ffffffu)!=0) ||
           (version==kLootVersion && (unpack32(row.data()+20)&~0x1ffffu)!=0)){ok=false;break;}
        hash=extend_hash(hash,row.data(),bytes);
        changes.push_back(decode(row,version));
    }
    std::vector<SourceConstructedBed> beds;
    beds.reserve(bed_count);
    for(std::uint32_t i=0;i<bed_count && ok;++i){
        std::array<unsigned char,24> row{};
        if(std::fread(row.data(),1,row.size(),file)!=row.size()){
            ok=false;break;
        }
        if(unpack32(row.data()+16)>3 || unpack32(row.data()+20)>1) {
            ok=false;break;
        }
        beds.push_back(decode_bed(row));
        hash=extend_hash(hash,row.data(),row.size());
    }
    std::vector<SourceFlagPole> poles;
    poles.reserve(flag_count);
    for(std::uint32_t i=0;i<flag_count && ok;++i){
        std::array<unsigned char,24> row{};
        if(std::fread(row.data(),1,row.size(),file)!=row.size()){
            ok=false;break;
        }
        const auto dye=unpack32(row.data()+16);
        const auto flags=unpack32(row.data()+20);
        if(dye>world_source::kSourceFlagMaxDye || flags>3u ||
           (flags&1u && !(flags&2u))) {
            ok=false;break;
        }
        poles.push_back(decode_flag_pole(row));
        hash=extend_hash(hash,row.data(),row.size());
    }
    std::vector<SourceGate> gates;
    gates.reserve(gate_count);
    for(std::uint32_t i=0;i<gate_count && ok;++i){
        std::array<unsigned char,96> row{};
        if(std::fread(row.data(),1,row.size(),file)!=row.size()){
            ok=false;break;
        }
        const auto combined=unpack32(row.data()+16);
        const auto animation=static_cast<std::uint16_t>(combined>>16);
        const auto frame=unpack32(row.data()+20);
        const auto flags=unpack32(row.data()+92);
        const auto gate=decode_gate(row);
        if(!world_source::source_gate_animation_frame_valid(animation,frame) ||
           flags>1u || gate.lock_state>2u || gate.digital>1u ||
           gate.window>1u || gate.window_side<-2 || gate.window_side>2 ||
           !std::isfinite(gate.opacity) || gate.opacity<0.0f ||
           gate.opacity>1.0f || !std::isfinite(gate.battery) ||
           gate.battery<0.0f || gate.battery>100.0f) {
            ok=false;break;
        }
        gates.push_back(gate);
        hash=extend_hash(hash,row.data(),row.size());
    }
    std::uint32_t expected{};
    if(ok)ok=read32(file,expected)&&expected==hash &&
              std::fgetc(file)==EOF && !std::ferror(file);
    if(std::fclose(file)!=0)ok=false;
    if(!ok || !world.restore_sprite_states(changes))return false;
    if(version==kGateVersion)
        return world.restore_source_constructed_state(beds,poles,gates);
    if(version==kFlagVersion)
        return world.restore_source_constructed_state(beds,poles);
    return world.restore_source_constructed_beds(beds);
}
} // namespace minidayz::persistence
