#pragma once

#include <string>

namespace fireplace {

class Application {
public:
    int run(int argc, char** argv);

private:
    bool parseArguments(int argc, char** argv);
    void printHelp() const;
    void printVersion() const;

    std::string style_ = "realistic";
    int fps_ = 24;
    double speed_ = 1.0;
    bool sparksEnabled_ = true;
    bool helpRequested_ = false;
    bool versionRequested_ = false;
};

} // namespace fireplace
