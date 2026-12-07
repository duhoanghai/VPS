#include "mpi/Message.h"
#include <mpi.h>
#include <cstring>
#include <stdexcept>

namespace golmpi {

Message Message::assignment(const FieldRegion& region) {
    Message message;
    message.fields[X_BEGIN] = region.beginX;
    message.fields[X_END] = region.endX;
    message.fields[BOARD_WIDTH] = region.width;
    message.fields[BOARD_HEIGHT] = region.height;
    return message;
}

Message Message::cell(int x, int y, int step, bool state) {
    Message message;
    message.fields[CELL_X] = x;
    message.fields[CELL_Y] = y;
    message.fields[CELL_STEP] = step;
    message.value = state;
    return message;
}

Message Message::barrier(int step, bool finished) {
    Message message;
    message.fields[BARRIER_STEP] = step;
    message.value = finished;
    return message;
}

FieldRegion Message::assignedRegion() const {
    FieldRegion region;
    region.beginX = fields[X_BEGIN];
    region.endX = fields[X_END];
    region.width = fields[BOARD_WIDTH];
    region.height = fields[BOARD_HEIGHT];
    return region;
}

namespace {

// Teil 1: Homogene Systeme. Native Byte-Reihenfolge ohne Struct-Padding.
int byteLength() {
    return static_cast<int>(4 * sizeof(int) + sizeof(unsigned char));
}

int encodeBytes(const Message& message, std::vector<char>& buffer) {
    std::memcpy(buffer.data(), message.fields, sizeof(message.fields));
    std::memcpy(buffer.data() + sizeof(message.fields), &message.value, 1);
    return byteLength();
}

Message decodeBytes(const std::vector<char>& buffer, int length) {
    if (length != byteLength()) {
        throw std::runtime_error("Ungueltige BYTE-Nachricht");
    }

    Message message;
    std::memcpy(message.fields, buffer.data(), sizeof(message.fields));
    std::memcpy(&message.value, buffer.data() + sizeof(message.fields), 1);
    return message;
}

// Teil 2: Heterogene Systeme. MPI verarbeitet die jeweiligen Datentypen.
int encodePacked(const Message& message, std::vector<char>& buffer) {
    int position = 0;
    const int bufferSize = static_cast<int>(buffer.size());

    MPI_Pack(message.fields, 4, MPI_INT, buffer.data(), bufferSize,
             &position, MPI_COMM_WORLD);
    MPI_Pack(&message.value, 1, MPI_UNSIGNED_CHAR, buffer.data(), bufferSize,
             &position, MPI_COMM_WORLD);

    // Nur die tatsaechlich gepackten Bytes werden versendet.
    return position;
}

Message decodePacked(std::vector<char>& buffer, int length) {
    Message message;
    int position = 0;

    // Dieselbe Reihenfolge und dieselben Typen wie beim Packen verwenden.
    MPI_Unpack(buffer.data(), length, &position, message.fields, 4,
               MPI_INT, MPI_COMM_WORLD);
    MPI_Unpack(buffer.data(), length, &position, &message.value, 1,
               MPI_UNSIGNED_CHAR, MPI_COMM_WORLD);

    if (position != length) {
        throw std::runtime_error("Ungueltige PACKED-Nachricht");
    }
    return message;
}

} // namespace

int capacity(bool packed) {
    if (!packed) {
        return byteLength();
    }

    // MPI_Pack_size liefert eine obere Schranke fuer den Platzbedarf.
    int integerBytes = 0;
    int valueBytes = 0;
    MPI_Pack_size(4, MPI_INT, MPI_COMM_WORLD, &integerBytes);
    MPI_Pack_size(1, MPI_UNSIGNED_CHAR, MPI_COMM_WORLD, &valueBytes);
    return integerBytes + valueBytes;
}

int encode(const Message& message, std::vector<char>& buffer, bool packed) {
    if (packed) {
        return encodePacked(message, buffer);
    }
    return encodeBytes(message, buffer);
}

Message decode(std::vector<char>& buffer, int length, bool packed) {
    if (length < 0 || length > static_cast<int>(buffer.size())) {
        throw std::runtime_error("Ungueltige Nachrichtengroesse");
    }

    if (packed) {
        return decodePacked(buffer, length);
    }
    return decodeBytes(buffer, length);
}

} // namespace golmpi
