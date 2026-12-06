#include <vectc/vectc.hpp>
#include <iostream>

int main() {
    try {
        if (!VC_IMPORT("updatedpfp.svg")) {
            std::cerr << "Import failed!\n";
            return 1;
        }

        VC_CORRUPTION(0.1);
        VC_CORRUPT();

        if (!VC_EXPORT("updatedpfp_corrupted.svg")) {
            std::cerr << "Export failed!\n";
            return 1;
        }

        std::cout << "Corruption complete!\n";
    }
    catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
