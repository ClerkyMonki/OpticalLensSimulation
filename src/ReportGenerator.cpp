#include "ReportGenerator.hpp"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace optics {

namespace {

std::size_t Utf8Length(const std::string& s) {
    std::size_t count = 0;
    for (unsigned char c : s) {
        if ((c & 0xC0) != 0x80) {
            ++count;
        }
    }
    return count;
}

std::string PadRightUtf8(const std::string& s, std::size_t targetCols) {
    const std::size_t len = Utf8Length(s);
    if (len >= targetCols) {
        return s + " ";
    }
    return s + std::string(targetCols - len, ' ');
}

std::string FormatVal(double v, int precision = 2) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(precision) << v;
    return os.str();
}

}

std::string ReportGenerator::FormatTextTable(const std::vector<ControlCase>& cases) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(2);
    os << "=====================================================================================================================\n";
    os << "КОНТРОЛЬНЫЕ РАСЧЁТЫ ТОНКОЙ СОБИРАЮЩЕЙ ЛИНЗЫ (f = "
       << (cases.empty() ? OpticsConfig::kDefaultFocalLengthCm : cases.front().input.focalLengthCm)
       << " см, h_o = "
       << (cases.empty() ? OpticsConfig::kDefaultObjectHeightCm : cases.front().input.objectHeightCm)
       << " см, eps = " << OpticsConfig::kFocusEpsilonCm << " см)\n";
    os << "Формулы: 1/f = 1/d_o + 1/d_i;  M = -d_i / d_o;  h_i = M * h_o\n";
    os << "=====================================================================================================================\n";

    os << PadRightUtf8("Режим", 26)
       << PadRightUtf8("Условие", 14)
       << PadRightUtf8("d_o (см)", 10)
       << PadRightUtf8("d_i (см)", 14)
       << PadRightUtf8("M (крат)", 10)
       << PadRightUtf8("h_i (см)", 10)
       << PadRightUtf8("Тип", 30)
       << "Ориентация\n";
    os << "---------------------------------------------------------------------------------------------------------------------\n";

    for (const auto& c : cases) {
        os << PadRightUtf8(c.name, 26)
           << PadRightUtf8(c.condition, 14)
           << PadRightUtf8(FormatVal(c.input.objectDistanceCm), 10);

        if (!c.result.hasFiniteImage) {
            os << PadRightUtf8("inf (фокус)", 14)
               << PadRightUtf8("—", 10)
               << PadRightUtf8("—", 10);
        } else {
            os << PadRightUtf8(FormatVal(c.result.imageDistanceCm), 14)
               << PadRightUtf8(FormatVal(c.result.magnification), 10)
               << PadRightUtf8(FormatVal(c.result.imageHeightCm), 10);
        }

        os << PadRightUtf8(OpticsEngine::ToString(c.result.imageType), 30)
           << OpticsEngine::ToString(c.result.orientation) << "\n";
    }

    os << "=====================================================================================================================\n";
    return os.str();
}

std::string ReportGenerator::FormatCsvTable(const std::vector<ControlCase>& cases) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(3);
    os << "Режим;Условие;f (см);d_o (см);h_o (см);d_i (см);M (крат);h_i (см);Тип;Ориентация;Статус\n";

    for (const auto& c : cases) {
        os << c.name << ";"
           << c.condition << ";"
           << c.input.focalLengthCm << ";"
           << c.input.objectDistanceCm << ";"
           << c.input.objectHeightCm << ";";

        if (!c.result.hasFiniteImage) {
            os << "inf;N/A;N/A;";
        } else {
            os << c.result.imageDistanceCm << ";"
               << c.result.magnification << ";"
               << c.result.imageHeightCm << ";";
        }

        os << OpticsEngine::ToString(c.result.imageType) << ";"
           << OpticsEngine::ToString(c.result.orientation) << ";"
           << c.result.statusMessage << "\n";
    }

    return os.str();
}

bool ReportGenerator::ExportControlReport(const std::string& txtPath,
                                          const std::string& csvPath,
                                          double focalLengthCm,
                                          double objectHeightCm) {
    const auto cases = OpticsEngine::GenerateControlCases(focalLengthCm, objectHeightCm);
    const std::string txt = FormatTextTable(cases);
    const std::string csv = FormatCsvTable(cases);

    std::cout << "\n" << txt << std::endl;

    bool ok = true;
    {
        std::ofstream fTxt(txtPath, std::ios::binary);
        if (fTxt.is_open()) {
            fTxt << txt;
        } else {
            ok = false;
        }
    }
    {
        std::ofstream fCsv(csvPath, std::ios::binary);
        if (fCsv.is_open()) {
            fCsv << "\xEF\xBB\xBF" << csv;
        } else {
            ok = false;
        }
    }
    return ok;
}

}
