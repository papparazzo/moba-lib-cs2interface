/*
 *  Project:    moba-lib-cs2interface
 *
 *  Copyright (C) 2026 Stefan Paproth <pappi-@gmx.de>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU Affero General Public License as
 *  published by the Free Software Foundation, either version 3 of the
 *  License, or (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *  GNU Affero General Public License for more details.
 *
 *  You should have received a copy of the GNU Affero General Public License
 *  along with this program. If not, see <https://www.gnu.org/licenses/agpl.txt>.
 *
 */

#pragma once

#include <cstdint>
#include <format>

enum class S88Bus {
    LOCAL = 0, // Link S88
    BUS_1 = 1,
    BUS_2 = 2,
    BUS_3 = 3
};

struct S88Info {
    S88Bus bus;
    int modul;    // 1-31
    int kontakt;  // 1-16
};

inline uint16_t fromS88InfoToLinkS88Address(const S88Info& info) {
    return static_cast<int>(info.bus) * 1000 + (info.modul - 1) * 16 + info.kontakt;
}

inline S88Info decodeLinkS88Address(const uint16_t adresse) {
    const int bus = adresse / 1000;
    const int lokal = adresse % 1000;

    if (bus > 3 || lokal == 0 || (bus == 0 && lokal > 16) || lokal > 496) {
        throw std::invalid_argument{std::format("invalid Link S88 address {} given", adresse).c_str()};
    }

    const int zeroBasedOffset = lokal - 1;
    const int modul = zeroBasedOffset / 16 + 1;
    const int kontakt = zeroBasedOffset % 16 + 1;

    return {static_cast<S88Bus>(bus), modul, kontakt};
}

inline std::string S88InfoToString(const S88Info& info) {
    switch (info.bus) {
        case S88Bus::LOCAL:
            return std::format("Link, Modul {}, Kontakt {}", info.modul, info.kontakt);
        case S88Bus::BUS_1:
            return std::format("Bus 1, Modul {}, Kontakt {}", info.modul, info.kontakt);
        case S88Bus::BUS_2:
            return std::format("Bus 2, Modul {}, Kontakt {}", info.modul, info.kontakt);
        case S88Bus::BUS_3:
            return std::format("Bus 3, Modul {}, Kontakt {}", info.modul, info.kontakt);
        default:
            throw std::invalid_argument{std::format("invalid S88 bus {} given", static_cast<int>(info.bus)).c_str()};
    }
}