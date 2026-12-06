#include <vectc/vectc.hpp>
#include <iostream>

int main() {
    try {
        if (!VC_IMPORT("drawing.svg")) {
            std::cerr << "Import failed!\n";
            return 1;
        }

        VC_CORRUPT_SEED(1234);

        if (!VC_EXPORT("corrupted.svg")) {
            std::cerr << "Export failed!\n";
            return 1;
        }

        std::cout << "VectC: corruption successful!\n";
    }
    catch (const std::exception& e) {
        std::cerr << "VectC: " << e.what() << '\n';
        return 1;
    }
}
