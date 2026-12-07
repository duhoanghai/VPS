#ifndef VPS_MPI_FIELD_REGION_H
#define VPS_MPI_FIELD_REGION_H

namespace golmpi {

// Ein Client bearbeitet alle Zeilen in diesem Spaltenintervall.
// Die rechte Grenze gehoert nicht mehr zum Bereich.
struct FieldRegion {
    int beginX = 0;
    int endX = 0;
    int width = 0;
    int height = 0;

    bool contains(int x, int y) const {
        return x >= beginX && x < endX && y >= 0 && y < height;
    }

    bool valid() const {
        return width > 0 && height > 0 &&
               beginX >= 0 && beginX <= endX && endX <= width;
    }
};

// Dieselbe Spaltenaufteilung wie in Aufgabe 2.
// long long verhindert einen Ueberlauf bei der Multiplikation.
inline int columnBoundary(int index, int width, int clients) {
    return static_cast<int>(static_cast<long long>(index) * width / clients);
}

} // namespace golmpi
#endif
