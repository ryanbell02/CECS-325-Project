#include <iostream>
#include <string>
#include <filesystem>
#include <vector>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <cstring>

int main() {
    std::filesystem::path currentPath {"/"};
    chdir(currentPath.c_str());

    std::cout << "Welcome to ElBee Shell" << std::endl << std::endl;

    std::cout << currentPath.string() << " $ ";

    std::vector<std::string> cmdHistory {};
    bool validCmd {true};
    std::string userInput;
    std::getline(std::cin, userInput);

    std::filesystem::path targetPath {"/"};
    while (true) {
        validCmd = true;
        if (userInput == "exit") {
            return 0;
        }
        else if (userInput == "workdir") {
            std::cout << "Working directory: " << currentPath.string() << std::endl;
        }
        else if (userInput == "list") {
            for (const auto& entry : std::filesystem::directory_iterator(currentPath)) {
                std::cout << relative(entry, currentPath).string();
                if (entry.is_directory()) {
                    std::cout << " (Directory)";
                }
                std::cout << std::endl;
            }
        }
        else if (userInput.starts_with("cd ")) {
            if (userInput.size() < 4) {
                std::cout << "No file path specified" << std::endl;
                std::cout << std::endl << currentPath.string() << " $ ";
                std::getline(std::cin, userInput);
                continue;
            }

            if (userInput.at(3) == '/') {
                targetPath = currentPath.root_directory() / userInput.substr(3, userInput.size() - 3);
            }
            else {
                targetPath = currentPath/ userInput.substr(3, userInput.size() - 3);
            }

            if (!exists(targetPath)) {
                std::cout << "Could not find path " << std::filesystem::absolute(targetPath) << std::endl;
            }
            else {
                std::cout << "Changed directory to " << std::filesystem::absolute(targetPath).string() << std::endl;
                currentPath = canonical(targetPath);
                chdir(absolute(currentPath).c_str());
            }
        }
        else if (userInput == "history") {
            for (auto cmd {cmdHistory.rbegin()}; cmd != cmdHistory.rend(); ++cmd) {
                std::cout << *cmd << std::endl;
            }
        }
        else {
            std::istringstream inputStream {userInput};
            std::filesystem::path filePath;
            inputStream >> filePath;
            if (!exists(filePath)) {
                std::cout << "No such command " << filePath << std::endl;
                validCmd = false;
            }
            else {
                std::vector<std::string> argVector;

                std::string tempString;
                std::string outputPath {""};
                while (inputStream >> tempString) {
                    if (tempString == ">") {
                        inputStream >> outputPath;
                        break;
                    }
                    argVector.push_back(tempString);
                }
                if (argVector.size() > 0 && argVector.back() == "") {
                    argVector.pop_back();
                }

                char** cargs {new char*[argVector.size() + 2]};

               cargs[0] = filePath.string().data();
                for (size_t i {0}; i < argVector.size(); ++i) {
                    cargs[i + 1] = argVector[i].data();
                }
                cargs[argVector.size() + 1] = nullptr;

                int cid {fork()};
                if (cid == 0) {
                    if (outputPath != "") {
                        int outputFile {open(outputPath.c_str(), O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR)};
                        dup2(outputFile, STDOUT_FILENO);
                        dup2(outputFile, STDERR_FILENO);
                    }
                    if (execv(filePath.c_str(), cargs) != 0) {
                        std::cout << "Error while trying to execute file " << absolute(targetPath) << std::endl;
                    }
                }

                int statusCode;
                waitpid(cid, &statusCode, 0);
                if (statusCode == 0) {
                    std::cout << "Program executed correctly" << std::endl;
                }
                delete[] cargs;
            }
        }

        if (validCmd) {
            cmdHistory.push_back(std::move(userInput));
        }
        std::cout << std::endl << currentPath.string() << " $ ";
        std::getline(std::cin, userInput);
    }
}