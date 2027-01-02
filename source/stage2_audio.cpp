#include "minidayz/stage2_audio.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <iterator>

namespace minidayz {
namespace {
constexpr std::size_t kMaximumClipBytes = 6 * 1024 * 1024;

std::uint16_t le16(const unsigned char* p) noexcept {
    return static_cast<std::uint16_t>(p[0]) |
           (static_cast<std::uint16_t>(p[1]) << 8);
}
std::uint32_t le32(const unsigned char* p) noexcept {
    return static_cast<std::uint32_t>(p[0]) |
           (static_cast<std::uint32_t>(p[1]) << 8) |
           (static_cast<std::uint32_t>(p[2]) << 16) |
           (static_cast<std::uint32_t>(p[3]) << 24);
}
}

bool Stage2Audio::load_wav(const char* path, Clip& destination) noexcept {
    // The original converted ROMFS sound is used, never a placeholder.
    std::FILE* file = std::fopen(path, "rb");
    if (!file) return false;
    unsigned char riff[12]{};
    if (std::fread(riff, 1, sizeof(riff), file) != sizeof(riff) ||
        std::memcmp(riff, "RIFF", 4) ||
        std::memcmp(riff + 8, "WAVE", 4)) {
        std::fclose(file);
        return false;
    }
    std::uint16_t format = 0, bits = 0, channels = 0, block_align = 0;
    std::uint32_t rate = 0, data_bytes = 0;
    long data_offset = -1;
    while (true) {
        unsigned char chunk[8]{};
        if (std::fread(chunk, 1, sizeof(chunk), file) != sizeof(chunk))
            break;
        const auto length = le32(chunk + 4);
        if (std::memcmp(chunk, "fmt ", 4) == 0) {
            unsigned char fmt[16]{};
            if (length < sizeof(fmt) || length > 4096 ||
                std::fread(fmt, 1, sizeof(fmt), file) != sizeof(fmt) ||
                std::fseek(file,
                    static_cast<long>(length - sizeof(fmt) + (length & 1)), SEEK_CUR))
                break;
            format = le16(fmt);
            channels = le16(fmt + 2);
            rate = le32(fmt + 4);
            block_align = le16(fmt + 12);
            bits = le16(fmt + 14);
        } else if (std::memcmp(chunk, "data", 4) == 0) {
            data_bytes = length;
            data_offset = std::ftell(file);
            break;
        } else {
            if (length > static_cast<std::uint32_t>(
                    std::numeric_limits<long>::max() - 1) ||
                std::fseek(file, static_cast<long>(length + (length & 1)),
                           SEEK_CUR)) break;
        }
    }
    if (format != 1 || (channels != 1 && channels != 2) ||
        (bits != 8 && bits != 16) ||
        rate < 8000 || rate > 48000 || data_offset < 0 ||
        block_align != channels * (bits / 8) ||
        data_bytes == 0 || data_bytes > kMaximumClipBytes ||
        data_bytes % block_align != 0 ||
        std::fseek(file, data_offset, SEEK_SET) != 0) {
        std::fclose(file);
        return false;
    }
    const auto frames = data_bytes / block_align;
    // CSND accepts PCM16 mono; downmix stereo source WAV in memory, leaving
    // both the original media/ and committed romfs/wav/ files unchanged.
    const std::uint16_t out_channels = csnd_ready_ ? 1u : channels;
    const auto output_bytes = static_cast<std::size_t>(frames) * out_channels * 2;
    void* audio = linearAlloc(output_bytes);
    if (!audio) { std::fclose(file); return false; }
    bool loaded = false;
    if (bits == 16 && out_channels == channels) {
        loaded = std::fread(audio, 1, data_bytes, file) == data_bytes;
    } else {
        // Never allocate a second multi-megabyte copy of ambient.wav.
        // Read small complete-frame blocks and decode directly into the
        // DMA-accessible final buffer. This also supports 8-bit PCM WAVs.
        unsigned char raw[4096]{};
        const std::size_t frames_per_block=sizeof(raw)/block_align;
        auto* output=static_cast<std::int16_t*>(audio);
        std::size_t done=0;
        loaded=frames_per_block!=0;
        while (loaded && done<frames) {
            const std::size_t count=(frames-done<frames_per_block)
                ?frames-done:frames_per_block;
            const std::size_t nbytes=count*block_align;
            if (std::fread(raw,1,nbytes,file)!=nbytes) {
                loaded=false;
                break;
            }
            for(std::size_t i=0;i<count;++i) {
                const auto sample=[&](std::size_t ch) noexcept -> int {
                    const std::size_t at=i*block_align+ch*(bits/8);
                    return bits==8 ? (static_cast<int>(raw[at])-128)*256
                        : static_cast<int>(static_cast<std::int16_t>(le16(raw+at)));
                };
                if (out_channels==1) {
                    const int left=sample(0);
                    output[done+i]=static_cast<std::int16_t>(
                        channels==2 ? (left+sample(1))/2 : left);
                } else {
                    for(std::size_t ch=0;ch<channels;++ch)
                        output[(done+i)*channels+ch]=static_cast<std::int16_t>(sample(ch));
                }
            }
            done+=count;
        }
    }
    std::fclose(file);
    if (!loaded) { linearFree(audio); return false; }
    destination.pcm = audio;
    destination.bytes = output_bytes;
    destination.frames = frames;
    destination.sample_rate = rate;
    destination.channels = out_channels;
    DSP_FlushDataCache(destination.pcm,destination.bytes);
    return true;
}

bool Stage2Audio::initialize() noexcept {
    if (ndsp_ready_ || csnd_ready_) return true;
    if (R_SUCCEEDED(ndspInit())) {
        ndsp_ready_ = true;
    } else if (R_SUCCEEDED(csndInit())) {
        // libctru NDSP needs a DSP component that may be absent from
        // emulator/homebrew SD storage. CSND works without dspfirm.cdc.
        // Assign distinct available CSND hardware channels per clip.
        csnd_ready_ = true;
        csnd_channels_.fill(-1);
        int next=0;
        for (int ch=0;ch<CSND_NUM_CHANNELS && next<static_cast<int>(kClipCount);++ch)
            if (csndChannels & (1u<<ch))
                csnd_channels_[static_cast<std::size_t>(next++)]=ch;
        // The original 13 voices are mandatory for existing menu,
        // crafting, rain and environment sounds. The new effects voice
        // is optional on CSND implementations that expose fewer than 14
        // usable channels: do not regress all audio merely because the
        // additional world-effects voice is unavailable.
        if (next<13) {
            shutdown();
            return false;
        }
    } else {
        return false;
    }
    constexpr const char* paths[6] = {
        "romfs:/wav/crafting.wav",
        "romfs:/wav/drop1.wav",
        "romfs:/wav/drop2.wav",
        "romfs:/wav/zippero.wav",
        "romfs:/wav/geardrop1.wav",
        "romfs:/wav/geardrop2.wav"
    };
    // rain_loop.wav is 5 MB. Load it only when Rain actually starts so
    // the original 3DS doesn't reserve that linear memory on dry days.
    bool any = false;
    for (std::size_t i=0;i<6;++i)
        any = load_wav(paths[i],clips_[i]) || any;
    if (!any) {
        shutdown();
        return false;
    }
    return true;
}

void Stage2Audio::poll_ambience_playback() noexcept {
    if (!csnd_ready_ || !ambient_play_attempted_ || !ambient_play_ok_)
        return;
    // Only query every 30 UI frames, not every rendering call: each query
    // executes a synchronous CSND service command.
    if (++csnd_status_frame_counter_ < 30) return;
    csnd_status_frame_counter_=0;
    const int channel=csnd_channels_[12];
    if (channel<0) { ambient_csnd_state_=-2; return; }
    u8 playing=0;
    const Result result=csndIsPlaying(static_cast<u32>(channel),&playing);
    ambient_csnd_state_=R_FAILED(result) ? -2 : (playing ? 1 : 0);
}

void Stage2Audio::set_muted(bool value) noexcept {
    if(muted_==value)return;
    muted_=value;
    if(muted_ && audio_ready()) {
        for(std::size_t voice=0;voice<kClipCount;++voice)
            stop_voice(voice);
        ambient_variant_=-1;
        menu_ambience_=false;
        weather_sample_variant_=-1;
        campfire_loop_playing_=false;
    }
}

void Stage2Audio::stop_voice(std::size_t which) noexcept {
    if (which>=kClipCount) return;
    if (ndsp_ready_) {
        ndspChnWaveBufClear(static_cast<int>(which));
        ndspChnReset(static_cast<int>(which));
        waves_[which]={};
    } else if (csnd_ready_ && csnd_channels_[which]>=0) {
        CSND_SetPlayStateR(static_cast<u32>(csnd_channels_[which]),0);
        (void)csndExecCmds(true);
    }
}

void Stage2Audio::set_ambient_gain(float gain) noexcept {
    if (csnd_ready_) {
        const int channel=csnd_channels_[12];
        if(channel>=0) {
            const u32 volume=CSND_VOL(gain,0.0f);
            CSND_SetVol(static_cast<u32>(channel),volume,volume);
            (void)csndExecCmds(true);
        }
    } else if (ndsp_ready_) {
        float mix[12]{};
        mix[0]=gain;
        mix[1]=gain;
        ndspChnSetMix(12,mix);
    }
}

void Stage2Audio::play(std::size_t which) noexcept {
    if (muted_ || !audio_ready() || which>=kClipCount) return;
    const auto& clip=clips_[which];
    if (!clip.pcm || clip.frames==0) return;
    if (which==12) {
        ambient_play_attempted_=false;
        ambient_play_ok_=false;
        ambient_csnd_state_=-1;
        csnd_status_frame_counter_=0;
    }
    stop_voice(which);
    const bool looping=(which==6 || which==12 || which==16);
    // Source world voice gains: -5 dB for car open, refuel, C4 boom and
    // repair; -10 dB for drinks, adrenaline_use and menu ambience; +10 dB
    // for f1_explode. Fireplace loop is fixed at -5 dB on voice 16.
    const int cue=loaded_world_cue_;
    const bool source_car_open=which==13u &&
        cue==static_cast<int>(OriginalWorldSound::carTrunkOpen);
    const bool source_item_drink=which==13u &&
        (cue==static_cast<int>(OriginalWorldSound::drinkSoda0) ||
         cue==static_cast<int>(OriginalWorldSound::eatingSoft0) ||
         cue==static_cast<int>(OriginalWorldSound::eatingCrunchy0) ||
         cue==static_cast<int>(OriginalWorldSound::whiskeyUse) ||
         cue==static_cast<int>(OriginalWorldSound::vitaminsUse) ||
         cue==static_cast<int>(OriginalWorldSound::adrenalineUse));
    const bool water_sip=which==13u &&
        (cue==static_cast<int>(OriginalWorldSound::waterSip) ||
         cue==static_cast<int>(OriginalWorldSound::bandage));
    const bool minus_five=which==13u &&
        (source_car_open ||
         cue==static_cast<int>(OriginalWorldSound::c4Boom) ||
         cue==static_cast<int>(OriginalWorldSound::actionRepair));
    // Compass 1091 activation action 187:81 plays pick_rifle at -8 dB.
    // Existing non-compass pick_rifle callers keep their source gain.
    const bool minus_eight=which==13u &&
        cue==static_cast<int>(OriginalWorldSound::compassPickRifle);
    const float gain=static_cast<int>(which)==reload_voice_?reload_gain_:
                     which==16u?combat_gain_:
                     which==17u?0.56234133f:
                     (which==12 && menu_ambience_)?0.31622777f:
                     which==13u &&
                       cue==static_cast<int>(OriginalWorldSound::f1Explode) ?
                         3.16227766f:
                     minus_eight?0.39810717f:
                     (minus_five || (which>=7 && which<=10))?0.56234133f:
                     source_item_drink?0.31622777f:water_sip?0.56234133f:1.0f;
    if (csnd_ready_) {
        const int channel=csnd_channels_[which];
        if (channel<0) return;
        const u32 flags=SOUND_FORMAT_16BIT|SOUND_LINEAR_INTERP|
            (looping?SOUND_REPEAT:SOUND_ONE_SHOT);
        const Result result=csndPlaySound(channel,flags,clip.sample_rate,
            gain,0.0f,clip.pcm,clip.pcm,static_cast<u32>(clip.bytes));
        if(which==12) {
            ambient_play_attempted_=true;
            ambient_play_ok_=R_SUCCEEDED(result);
        }
        return;
    }
    const int channel = static_cast<int>(which);
    ndspChnSetRate(channel, static_cast<float>(clip.sample_rate));
    ndspChnSetFormat(channel, clip.channels==1
        ? NDSP_FORMAT_MONO_PCM16 : NDSP_FORMAT_STEREO_PCM16);
    float mix[12]{};
    mix[0]=gain;
    mix[1]=gain;
    ndspChnSetMix(channel,mix);
    auto& wave=waves_[which];
    wave={};
    wave.data_vaddr=clip.pcm;
    wave.nsamples=clip.frames;
    wave.looping=looping;
    ndspChnWaveBufAdd(channel,&wave);
    if (which==12) {
        ambient_play_attempted_=true;
        ambient_play_ok_=true;
    }
}

void Stage2Audio::play_crafting() noexcept {
    play(0);
}

void Stage2Audio::play_original_world_sound(OriginalWorldSound cue) noexcept {
    // The original source chooses chop1..4, treefall_02/03, and door
    // wood/metal sounds in separate event branches. The caller must
    // evaluate that event before choosing this actual recorded WAV.
    if (muted_ || !audio_ready()) return;
    constexpr const char* files[]{
        "romfs:/wav/chop.wav",
        "romfs:/wav/chop2.wav",
        "romfs:/wav/chop3.wav",
        "romfs:/wav/chop4.wav",
        "romfs:/wav/treefall_02.wav",
        "romfs:/wav/treefall_03.wav",
        "romfs:/wav/open_door.wav",
        "romfs:/wav/close_door.wav",
        "romfs:/wav/open_door_metal.wav",
        "romfs:/wav/close_door_metal.wav",
        "romfs:/wav/open.wav", // Root car Sprite241 Audio.Play("open",-5)
        "romfs:/wav/drinksoda_0.wav", // Root item63 Audio.Play("DrinkSoda_0",-10)
        "romfs:/wav/eatingsoft_0.wav",
        "romfs:/wav/eatingcrunchy_0.wav",
        "romfs:/wav/whiskey.wav",
        "romfs:/wav/md_canteen_fill.wav",
        "romfs:/wav/bandage.wav", // original bandage and rags, -5 dB
        "romfs:/wav/whiskey.wav", // item25 uses -10 dB, unlike bottle sips
        "romfs:/wav/vitamins.wav",
        "romfs:/wav/nuko.wav",
        "romfs:/wav/tear_fabric.wav",
        "romfs:/wav/matchstrike_2.wav", "romfs:/wav/lighter_0.wav",
        "romfs:/wav/smoking_1.wav", "romfs:/wav/smoking_2.wav",
        "romfs:/wav/plast.wav", // original item118 Audio.Play("Plast",-5)
        "romfs:/wav/action_refuel_0.wav", // root 797144812481933, -5 dB
        // Root 912026894127838/368947078411327, volume 0 dB.
        "romfs:/wav/car_engine_start_uaz.wav",
        "romfs:/wav/car_engine_stop_uaz.wav",
        "romfs:/wav/radio_noise.wav",
        "romfs:/wav/flaregun_shot.wav",
        "romfs:/wav/flare_throw.wav",
        "romfs:/wav/shengdan.wav",
        "romfs:/wav/pick_rifle.wav",
        "romfs:/wav/pick_pistol.wav",
        "romfs:/wav/adrenaline_use.wav", // items 45 and 710, -10 dB
        "romfs:/wav/match_burn.wav",     // campfire items 24/125, 0 dB
        "romfs:/wav/c4_boom.wav",        // C-4 detonation, -5 dB
        "romfs:/wav/f1_explode.wav",     // C-4 explosion, +10 dB
        "romfs:/wav/action_repair_0.wav", // blowtorch repair, -5 dB
        "romfs:/wav/zippero.wav",        // flag hang/dye/take events
        "romfs:/wav/trap_bear_0.wav",    // flag pole dismantle event
        "romfs:/wav/sks_close_1.wav",    // gate_set / gate_dguest events
        "romfs:/wav/shotgun_open.wav",   // gate_rmlock event
        "romfs:/wav/pick_rifle.wav"      // Compass 1091 activation, -8 dB
    };
    const auto index=static_cast<std::size_t>(cue);
    if (index>=sizeof(files)/sizeof(files[0])) return;
    // Source treefall can follow a chop in the same event chain. Give it a
    // separate voice so loading the fall sample does not stop the chop.
    // When CSND exposes fewer than 15 channels, voice 14 is optional:
    // preserve the existing effects channel rather than crashing.
    const bool treefall=index==static_cast<std::size_t>(OriginalWorldSound::treefall02) ||
                        index==static_cast<std::size_t>(OriginalWorldSound::treefall03);
    // C-4 detonation plays c4_boom and f1_explode together. Give c4_boom its
    // own optional voice so loading f1_explode does not cut it off.
    const bool c4_boom=index==static_cast<std::size_t>(OriginalWorldSound::c4Boom);
    const std::size_t voice=c4_boom ?
        ((csnd_ready_ && csnd_channels_[17]<0) ? 13u : 17u) :
        (treefall ? 14u : 13u);
    if (csnd_ready_ && csnd_channels_[voice]<0) return;
    if(static_cast<int>(voice)==reload_voice_){
        reload_voice_=-1;
        loaded_reload_cue_=-1;
        loaded_world_cue_=-1;
    }
    int& loaded_cue=voice==17u ? loaded_c4_cue_ :
                    (treefall ? loaded_treefall_cue_ : loaded_world_cue_);
    if (loaded_cue!=static_cast<int>(index)) {
        stop_voice(voice);
        // A doorway plays the open cue, then the close cue. The shared world
        // voice used to free and reread each WAV from ROMFS in the frame that
        // changed it, which stalls once per door pass. Keep the other door
        // cue in one spare buffer so the open/close pair alternates without
        // touching the filesystem again.
        const bool door_cue=index>=6u && index<=9u;
        const bool previous_door=loaded_cue>=6 && loaded_cue<=9;
        if (door_cue && world_spare_cue_==static_cast<int>(index)) {
            if (previous_door) {
                Clip previous=clips_[voice];
                clips_[voice]=world_spare_;
                world_spare_=previous;
                world_spare_cue_=loaded_cue;
            } else {
                if (clips_[voice].pcm) linearFree(clips_[voice].pcm);
                clips_[voice]=world_spare_;
                world_spare_={};
                world_spare_cue_=-1;
            }
            waves_[voice]={};
            loaded_cue=static_cast<int>(index);
        } else {
            if (door_cue && previous_door) {
                if (world_spare_.pcm) linearFree(world_spare_.pcm);
                world_spare_=clips_[voice];
                world_spare_cue_=loaded_cue;
            } else if (clips_[voice].pcm) {
                linearFree(clips_[voice].pcm);
            }
            clips_[voice]={};
            waves_[voice]={};
            loaded_cue=-1;
            if(!load_wav(files[index],clips_[voice]))return;
            loaded_cue=static_cast<int>(index);
        }
    }
    play(voice);
}

void Stage2Audio::play_original_reload_sound(items::SourceReloadCue cue,float gain) noexcept {
    if(muted_ || !audio_ready())return;
    const auto index=static_cast<std::size_t>(cue);
    if(!index || index>=std::size(items::kSourceReloadWavs))return;
    // Independent voice on NDSP and CSND when available; otherwise share
    // the existing optional world voice on channel-limited emulators.
    const std::size_t voice=csnd_ready_ && csnd_channels_[15]<0?13u:15u;
    if(csnd_ready_ && csnd_channels_[voice]<0)return;
    if(reload_voice_!=static_cast<int>(voice) || loaded_reload_cue_!=static_cast<int>(index)){
        stop_voice(voice);
        if(clips_[voice].pcm)linearFree(clips_[voice].pcm);
        clips_[voice]={};waves_[voice]={};
        if(voice==13u)loaded_world_cue_=-1;
        reload_voice_=-1;loaded_reload_cue_=-1;
        char path[64]{};
        std::snprintf(path,sizeof(path),"romfs:/wav/%s.wav",items::kSourceReloadWavs[index]);
        if(!load_wav(path,clips_[voice]))return;
        reload_voice_=static_cast<int>(voice);
        loaded_reload_cue_=static_cast<int>(index);
    }
    reload_gain_=gain;
    play(voice);
}

void Stage2Audio::play_original_combat_sound(const char* wav_base,
                                              float gain) noexcept {
    if(muted_ || !audio_ready() || !wav_base || !*wav_base)return;
    constexpr std::size_t voice=16u;
    if(csnd_ready_ && csnd_channels_[voice]<0)return;
    if(std::strcmp(loaded_combat_wav_,wav_base)!=0){
        stop_voice(voice);
        if(clips_[voice].pcm)linearFree(clips_[voice].pcm);
        clips_[voice]={};waves_[voice]={};
        loaded_combat_wav_[0]=0;
        char path[96]{};
        std::snprintf(path,sizeof(path),"romfs:/wav/%s.wav",wav_base);
        if(!load_wav(path,clips_[voice]))return;
        std::snprintf(loaded_combat_wav_,sizeof(loaded_combat_wav_),"%s",wav_base);
    }
    combat_gain_=gain;
    play(voice);
}

void Stage2Audio::play_item_drop() noexcept {
    // Original source chooses between drop1 and drop2. Alternate the two
    // existing clips without inventing a replacement sound.
    play(1u + (drop_serial_++ % 2u));
}

void Stage2Audio::play_equipment_drop() noexcept {
    // Original Drop_outerwear/Drop_pants/Drop_vest/Drop_backpack use
    // choose("geardrop1","geardrop2") in the Construct audio action.
    play(4u + (gear_drop_serial_++ % 2u));
}

void Stage2Audio::play_backpack_zip() noexcept {
    // Source event 443039046724475 plays zippero for backpack activation.
    play(3);
}

void Stage2Audio::play_footstep(terrain::FootstepSurface surface, std::uint32_t choice) noexcept {
    if (muted_ || !audio_ready()) return;
    // Original WAV sets are grouped by terrain in the Construct source.
    // Each NDSP footstep voice retains its own variant until the surface
    // actually changes, avoiding WAV reloads on every step.
    const char* prefix = nullptr;
    switch (surface) {
    case terrain::FootstepSurface::road: prefix = "road_run"; break;
    case terrain::FootstepSurface::forest: prefix = "forest_run"; break;
    case terrain::FootstepSurface::sand: prefix = "sand_run"; break;
    case terrain::FootstepSurface::snow: prefix = "snow_run"; break;
    case terrain::FootstepSurface::shallow_water: prefix = "swamp_step"; break;
    case terrain::FootstepSurface::wood: prefix = "wood"; break;
    case terrain::FootstepSurface::concrete: prefix = "concrete_run"; break;
    default: prefix = "run"; break;
    }
    const unsigned variant=choice >> 30;
    const std::size_t voice=7u+variant;
    const unsigned source_variant=variant+1u;
    const auto surface_id=static_cast<int>(surface);
    if (loaded_step_surfaces_[variant]!=surface_id) {
        stop_voice(voice);
        if (clips_[voice].pcm) linearFree(clips_[voice].pcm);
        clips_[voice]={};
        waves_[voice]={};
        loaded_step_surfaces_[variant]=-1;
        char path[80]{};
        std::snprintf(path,sizeof(path),"romfs:/wav/%s_%u.wav",
                      prefix,source_variant);
        if (!load_wav(path,clips_[voice])) return;
        loaded_step_surfaces_[variant]=surface_id;
    }
    play(voice);
}

void Stage2Audio::play_item_pickup() noexcept {
    if (muted_ || !audio_ready()) return;
    const int variant=static_cast<int>(pickup_serial_++ & 1u);
    constexpr const char* paths[2]={"romfs:/wav/pick1.wav",
                                    "romfs:/wav/pick2.wav"};
    constexpr std::size_t voice=11;
    if (loaded_pickup_variant_!=variant) {
        stop_voice(voice);
        if (clips_[voice].pcm) linearFree(clips_[voice].pcm);
        clips_[voice]={};
        waves_[voice]={};
        loaded_pickup_variant_=-1;
        if (!load_wav(paths[variant],clips_[voice])) return;
        loaded_pickup_variant_=variant;
    }
    play(voice);
}

void Stage2Audio::start_menu_ambience() noexcept {
    // Original Menu_Events/Menu_init event 9948355272197826:
    // play ambient looping at -10 dB. Reuse the gameplay day-ambience
    // sample and NDSP voice so a menu->daytime game transition is seamless.
    if (!audio_ready() || muted_ || (ambient_variant_==0 && menu_ambience_)) return;
    set_environment_ambience(false,false);
    if (ambient_variant_!=0 || !clips_[12].pcm) return;
    constexpr float kOriginalMenuGain = 0.31622777f; // 10^(-10/20)
    set_ambient_gain(kOriginalMenuGain);
    menu_ambience_=true;
}

void Stage2Audio::set_environment_ambience(bool night,bool winter) noexcept {
    if (!audio_ready() || muted_) return;
    const int wanted=(winter ? 2 : 0) + (night ? 1 : 0);
    if (ambient_variant_==wanted) {
        if (menu_ambience_) {
            // Restore gameplay gain without restarting the shared loop.
            set_ambient_gain(1.0f);
            menu_ambience_=false;
        }
        return;
    }
    stop_environment_ambience();
    // Original day, night and winter loops. Original ground_lvl5 is snowy;
    // later-world autumn artwork does not use the winter sound variants.
    // Load one loop on demand to protect original 3DS linear memory.
    constexpr const char* paths[4]={
        "romfs:/wav/ambient.wav",
        "romfs:/wav/night_loop.wav",
        "romfs:/wav/md_winter_amb.wav",
        "romfs:/wav/md_winter_night_amb.wav"
    };
    const char* path=paths[wanted];
    // Do not hammer the SD/RomFS with a multi-megabyte WAV load every
    // frame if this optional ambience cannot fit in 3DS linear memory.
    ambient_variant_=wanted;
    if (!load_wav(path,clips_[12])) {
        // Keep variant as attempted to avoid retrying multi-MB loads each
        // frame, but report the missing buffer on the Options screen.
        return;
    }
    play(12);
}

void Stage2Audio::stop_environment_ambience() noexcept {
    if (audio_ready()) stop_voice(12);
    if (clips_[12].pcm) linearFree(clips_[12].pcm);
    clips_[12]={};
    waves_[12]={};
    ambient_variant_=-1;
    menu_ambience_=false;
    ambient_play_attempted_=false;
    ambient_play_ok_=false;
    ambient_csnd_state_=-1;
    csnd_status_frame_counter_=0;
    // Rain has its own NDSP voice and independent buffer lifetime. Changing
    // day/night ambience must not invalidate the active weather sample.
}

void Stage2Audio::set_weather_sample_variant(int variant) noexcept {
    if (!audio_ready() || muted_) return;
    if (weather_sample_variant_==variant && clips_[6].pcm) return;
    stop_rain_loop();
    // The original audio tag rain_roof refers to the rainroof asset
    // (root project[7]: rainroof.m4a/.ogg), not rain_roof.wav.
    const char* path=variant==1 ? "romfs:/wav/blizzard.wav" :
                     variant==2 ? "romfs:/wav/rainroof.wav" :
                                  "romfs:/wav/rain_loop.wav";
    if (!load_wav(path,clips_[6])) return;
    weather_sample_variant_=variant;
    play(6);
}

void Stage2Audio::start_rain_loop(bool blizzard) noexcept {
    set_weather_sample_variant(blizzard?1:0);
}

void Stage2Audio::set_rain_sheltered(bool sheltered) noexcept {
    // House events set muted state of two source rain tags. Use a single
    // looping 3DS weather voice and the actual recorded samples, switching
    // only on a state transition. Blizzard is a separate original cue.
    if (weather_sample_variant_==0 || weather_sample_variant_==2)
        set_weather_sample_variant(sheltered?2:0);
}

void Stage2Audio::stop_rain_loop() noexcept {
    // Stop the dedicated rain voice without interrupting crafting,
    // footsteps, backpacks or equipment audio on other channels.
    if (audio_ready()) stop_voice(6);
    if (clips_[6].pcm) linearFree(clips_[6].pcm);
    clips_[6]={};
    waves_[6]={};
    weather_sample_variant_=-1;
}

void Stage2Audio::set_campfire_loop(bool active) noexcept {
    if (active) {
        if (muted_ || !audio_ready() || campfire_loop_playing_) return;
        if (csnd_ready_ && csnd_channels_[16]<0) return;
        if (!clips_[16].pcm) {
            if (campfire_loop_attempted_) return;
            campfire_loop_attempted_=true;
            if (!load_wav("romfs:/wav/fireplace_loop.wav",clips_[16]))
                return;
        }
        play(16);
        campfire_loop_playing_=clips_[16].pcm!=nullptr;
        return;
    }
    if (campfire_loop_playing_ || clips_[16].pcm || campfire_loop_attempted_) {
        if (audio_ready()) stop_voice(16);
        if (clips_[16].pcm) linearFree(clips_[16].pcm);
        clips_[16]={};
        waves_[16]={};
    }
    campfire_loop_playing_=false;
    campfire_loop_attempted_=false;
}

void Stage2Audio::shutdown() noexcept {
    if (ndsp_ready_) {
        for (std::size_t i=0;i<kClipCount;++i) stop_voice(i);
        ndspExit();
        ndsp_ready_ = false;
    }
    if (csnd_ready_) {
        for (std::size_t i=0;i<kClipCount;++i) stop_voice(i);
        csndExit();
        csnd_ready_ = false;
    }
    for (auto& clip:clips_) {
        if (clip.pcm) linearFree(clip.pcm);
        clip={};
    }
    if (world_spare_.pcm) linearFree(world_spare_.pcm);
    world_spare_={};
    world_spare_cue_=-1;
    waves_={};
    drop_serial_=0;
    gear_drop_serial_=0;
    pickup_serial_=0;
    loaded_step_surfaces_={{-1,-1,-1,-1}};
    loaded_pickup_variant_=-1;
    ambient_variant_=-1;
    menu_ambience_=false;
    ambient_play_attempted_=false;
    ambient_play_ok_=false;
    ambient_csnd_state_=-1;
    csnd_status_frame_counter_=0;
    weather_sample_variant_=-1;
    loaded_world_cue_=-1;
    loaded_c4_cue_=-1;
    loaded_treefall_cue_=-1;
    loaded_reload_cue_=-1;reload_voice_=-1;reload_gain_=1.0f;
    campfire_loop_playing_=false;
    campfire_loop_attempted_=false;
}
}
