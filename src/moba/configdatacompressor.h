/*
 *  Project:    moba-lib-cs2interface
 *
 *  Copyright (C) 2020 Stefan Paproth <pappi-@gmx.de>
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

#include <vector>
// ReSharper disable once CppUnusedIncludeDirective
#include <cstdint>
#include <string>
#include <cstddef>
// ReSharper disable once CppUnusedIncludeDirective
#include <vector>

class ConfigDataCompressor {
public:
    struct ConfigData final {
        std::uint32_t dataLengthDecompressed{0};
        std::uint32_t dataLengthCompressed{0};
        std::uint16_t crc{0};

        std::vector<std::uint8_t> dataCompressed{};
    };

    static ConfigData zipData(const std::string &data);

    static std::string unzipData(const ConfigData &configData);

private:
    static constexpr std::uint32_t MAX_UNCOMPRESSED_SIZE = 16 * 1024 * 1024; // 16 MB

    static std::uint16_t getCRC(const std::uint8_t *data, std::size_t length);

    static std::uint16_t updateCRC(std::uint16_t crc, std::uint8_t input);
};

