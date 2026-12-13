#include "spectral/processor.h"
#include <algorithm>
#include <unordered_map>

namespace spectral {

void ProcessorRouter::process(int num_frames) {
    // Simple sequential processing - topological sort not needed for our use case
    for (auto& p : processors) {
        p->process(num_frames);
    }
}

} // namespace spectral