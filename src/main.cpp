#include <iostream>

namespace sioms {

/**
 * @brief Returns the application banner title.
 * @return Banner title string.
 */
const char* appTitle() {
    return "SMART INVENTORY & ORDER MANAGEMENT";
}

}  // namespace sioms

int main() {
    std::cout << sioms::appTitle() << " - Phase 0 Skeleton\n";
    return 0;
}
