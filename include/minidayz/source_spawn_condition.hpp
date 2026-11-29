#pragma once
#include "minidayz/source_water_container.hpp"
#include <cstdint>

namespace minidayz::items {
// Spawn_drop root 5418835019314848, direct Set instance variable 6
// actions. Group identical source choose expressions without losing
// duplicated weights. This applies only to newly spawned default loot,
// never to player-dropped items or explicit source condition overrides.
constexpr unsigned source_spawn_wear_pool(std::uint16_t id) noexcept {
    switch(id) {
    case 151:case 152:case 153:case 154:case 155:case 156:case 157:
    case 158:case 159:case 160:case 161:case 162:case 164:case 165:
    case 166:case 167:case 168:case 169:case 170:case 171:case 172:
    case 173:case 174:case 175:case 177:case 178:case 180:case 181:
    case 182:case 183:case 184:case 185:case 186:case 188:case 189:
    case 190:case 191:case 192:case 193:case 194:case 195:case 197:
    case 198:case 199:case 200:case 201:case 202:case 203:case 204:
    case 205:case 206:case 207:case 208:case 211:case 213:case 230:
    case 231:case 232:case 233:case 234:case 235:case 236:case 237:
    case 238:case 239:case 240:case 241:case 242:case 243:case 244:
    case 245:case 246:case 250:case 251:case 252:case 253:case 254:
    case 255:case 256:case 257:case 258:case 259:case 260:case 261:
    case 262:case 263:case 264:case 265:case 266:case 267:case 268:
    case 269:case 270:case 271:case 272:case 273:case 274:case 275:
    case 276:case 277:case 300:case 301:case 302:case 303:case 304:
    case 305:case 306:case 307:case 350:case 352:case 353:case 354:
    case 355:case 356:case 357:case 358:case 359:case 360:case 361:
    case 362:case 363:case 364:case 365:case 366:case 367:case 368:
    case 400:case 401:case 402:case 403:case 404:case 405:case 406:
    case 407:case 408:case 450:case 451:case 452:case 453:case 457:
    case 458:case 459:case 460:case 462:return 1;
    case 176:case 179:return 2;
    case 196:case 212:case 215:case 216:case 409:case 410:case 411:
    case 412:case 413:case 414:case 415:return 3;
    case 214:return 4;
    case 163:case 187:case 209:case 210:case 454:case 455:case 456:return 5;
    default:return 0;
    }
}
constexpr bool source_spawn_condition_needs_rng(std::uint16_t id) noexcept {
    const auto pool=source_spawn_wear_pool(id);
    return source_has_random_container_charge(id) || (pool>=1 && pool<=4);
}
constexpr std::uint8_t source_spawn_condition(std::uint16_t id,
                                               std::uint32_t draw) noexcept {
    if(source_has_random_container_charge(id))
        return source_initial_container_charge(id,draw);
    constexpr std::uint8_t usual[]{25,25,50,50,75,100};
    constexpr std::uint8_t higher[]{50,50,75,100};
    switch(source_spawn_wear_pool(id)) {
    case 1:return usual[(static_cast<std::uint64_t>(draw)*6u)>>32];
    case 2:return higher[(static_cast<std::uint64_t>(draw)*4u)>>32];
    case 3:case 5:return 100;
    case 4:return 0;
    default:return 255; // use authored Map template condition
    }
}
template<class Random>
inline std::uint8_t source_new_loot_condition(std::uint16_t id,Random& random) noexcept {
    return source_spawn_condition(id,source_spawn_condition_needs_rng(id)?random():0u);
}
} // namespace minidayz::items
