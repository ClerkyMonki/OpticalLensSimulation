#pragma once

#include "OpticsEngine.hpp"

#include <string>
#include <vector>

namespace optics {

class ReportGenerator {
public:
    [[nodiscard]] static std::string FormatTextTable(const std::vector<ControlCase>& cases);

    [[nodiscard]] static std::string FormatCsvTable(const std::vector<ControlCase>& cases);

    static bool ExportControlReport(const std::string& txtPath,
                                    const std::string& csvPath,
                                    double focalLengthCm = OpticsConfig::kDefaultFocalLengthCm,
                                    double objectHeightCm = OpticsConfig::kDefaultObjectHeightCm);
};

}
