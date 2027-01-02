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

#include "configdatacompressor.h"

#define ZLIB_CONST
#include <iostream>
#include <zlib.h>

#include <limits>
#include <ostream>

#include "configexception.h"

namespace {
    struct ZipInflateStream final {
        ZipInflateStream() {
            if(inflateInit(&strm) != Z_OK) {
                throw ConfigException{"inflateInit failed"};
            }
        }

        ~ZipInflateStream() {
            inflateEnd(&strm);
        }

        ZipInflateStream(const ZipInflateStream&) = delete;
        ZipInflateStream& operator=(const ZipInflateStream&) = delete;

        z_stream strm{};
    };

    struct ZipDeflateStream final {
        ZipDeflateStream() {
            if(deflateInit(&strm, Z_DEFAULT_COMPRESSION) != Z_OK) {
                throw ConfigException{"deflateInit failed"};
            }
        }

        ~ZipDeflateStream() {
            deflateEnd(&strm);
        }

        ZipDeflateStream(const ZipDeflateStream&) = delete;
        ZipDeflateStream& operator=(const ZipDeflateStream&) = delete;

        z_stream strm{};
    };
}

ConfigDataCompressor::ConfigData ConfigDataCompressor::zipData(const std::string& data) {
    if(data.size() > MAX_UNCOMPRESSED_SIZE) {
        throw ConfigException{"decompressed data exceeds maximum allowed size"};
    }

    ConfigData configData;
    configData.dataLengthDecompressed = static_cast<std::uint32_t>(data.size());

    if(configData.dataLengthDecompressed == 0) {
        return configData;
    }

    const auto maxCompressed = compressBound(configData.dataLengthDecompressed);
    if(maxCompressed > std::numeric_limits<uInt>::max() - 12) {
        throw ConfigException{"compressed data too large"};
    }
    const auto outCapacity = static_cast<uInt>(maxCompressed);

    configData.dataCompressed.resize(4 + outCapacity);

    const std::uint32_t len = configData.dataLengthDecompressed;
    configData.dataCompressed[0] = static_cast<std::uint8_t>(len >> 24 & 0xFF);
    configData.dataCompressed[1] = static_cast<std::uint8_t>(len >> 16 & 0xFF);
    configData.dataCompressed[2] = static_cast<std::uint8_t>(len >> 8 & 0xFF);
    configData.dataCompressed[3] = static_cast<std::uint8_t>(len & 0xFF);

    ZipDeflateStream zipStream;
    zipStream.strm.next_in = reinterpret_cast<const Bytef*>(data.data());
    zipStream.strm.avail_in = configData.dataLengthDecompressed;
    zipStream.strm.next_out = &configData.dataCompressed[4];
    zipStream.strm.avail_out = outCapacity;

    if(deflate(&zipStream.strm, Z_FINISH) != Z_STREAM_END) {
        throw ConfigException{"compression of stream failed"};
    }

    const auto compressedSize = outCapacity - zipStream.strm.avail_out;
    configData.dataCompressed.resize(4 + compressedSize);

    configData.dataLengthCompressed = static_cast<std::uint32_t>(configData.dataCompressed.size());

    if(
        const auto remainder = configData.dataCompressed.size() % 8;
        remainder != 0
    ) {
        configData.dataCompressed.resize(configData.dataCompressed.size() + (8 - remainder), 0x00);
    }

    configData.dataLengthCompressed = static_cast<std::uint32_t>(configData.dataCompressed.size());
    configData.crc = getCRC(configData.dataCompressed.data(), configData.dataCompressed.size());

    return configData;
}

std::string ConfigDataCompressor::unzipData(const ConfigData &configData) {
    const std::size_t expectedPaddedSize = configData.dataLengthCompressed + 7 & ~std::size_t{7};

    if(configData.dataCompressed.size() != expectedPaddedSize) {
        throw ConfigException{"compressed data length mismatch"};
    }

    if(configData.dataLengthDecompressed > MAX_UNCOMPRESSED_SIZE) {
        throw ConfigException{"decompressed data length exceeds maximum allowed size"};
    }

    if(configData.dataLengthDecompressed == 0 && configData.dataCompressed.empty()) {
        if (configData.crc != 0) {
            throw ConfigException{"crc-check failed for empty data!"};
        }
        return "";
    }

    if(configData.dataCompressed.size() < 4) {
        throw ConfigException{"compressed data too small"};
    }

    if(getCRC(configData.dataCompressed.data(), configData.dataCompressed.size()) != configData.crc) {
        throw ConfigException{"crc-check failed!"};
    }

    const std::size_t payloadSize = configData.dataCompressed.size() - 4;
    if(payloadSize == 0 || payloadSize > std::numeric_limits<uInt>::max()) {
        throw ConfigException{"invalid compressed payload size"};
    }

    std::string out(configData.dataLengthDecompressed, '\0');

    ZipInflateStream zipStream;
    zipStream.strm.next_in = configData.dataCompressed.data() + 4;
    zipStream.strm.avail_in = static_cast<uInt>(payloadSize);
    zipStream.strm.next_out = reinterpret_cast<Bytef*>(out.data());
    zipStream.strm.avail_out = static_cast<uInt>(out.size());

    if(inflate(&zipStream.strm, Z_FINISH) != Z_STREAM_END) {
        throw ConfigException{"decompression of stream failed"};
    }

    // Sicherstellen, dass exakt so viele Bytes entpackt wurden wie erwartet
    if (zipStream.strm.avail_out != 0) {
        throw ConfigException{"decompressed size mismatch"};
    }

    return out;
}

std::uint16_t ConfigDataCompressor::getCRC(const std::uint8_t *data, const std::size_t length) {
    std::uint16_t crc = 0xFFFF;

    for(std::size_t count = 0; count < length; ++count) {
        crc = updateCRC(crc, *data++);
    }
    return crc;
}

std::uint16_t ConfigDataCompressor::updateCRC(std::uint16_t crc, const std::uint8_t input) {
    crc ^= static_cast<std::uint16_t>(input) << 8;
    for(int i = 0; i < 8; ++i) {
        if((crc & 0x8000) != 0) {
            crc = static_cast<std::uint16_t>(crc << 1 ^ 0x1021);
        } else {
            crc = static_cast<std::uint16_t>(crc << 1);
        }
    }
    return crc;
}
