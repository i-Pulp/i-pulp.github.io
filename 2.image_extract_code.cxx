//outputname is the name of the output file
/*filepath is path of the directory that 
you want to extract images from*/
//paste github.api/recursive1 here -- 
//tree_response.json .... Next to main cpp file
//SHA may cause problem while loading images (404 error).
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

#define outputname "Baby.json"
#define filepath "Images/Category/Baby_Products"

static std::string toLower(std::string s) {
    for (char& c : s) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return s;
}

static bool hasImageExtension(const std::string& filename) {
    auto pos = filename.find_last_of('.');
    if (pos == std::string::npos) return false;
    std::string ext = toLower(filename.substr(pos));
    return ext == ".png" || ext == ".jpg" || ext == ".jpeg" ||
           ext == ".webp" || ext == ".gif" || ext == ".avif";
}

static std::string encodeUrlPath(const std::string& pathStr) {
    std::string out;
    for (unsigned char c : pathStr) {
        if (c == '/') {
            out += '/';
        } else if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            out += static_cast<char>(c);
        } else {
            char buf[4];
            std::snprintf(buf, sizeof(buf), "%%%02X", static_cast<unsigned int>(c));
            out += buf;
        }
    }
    return out;
}

static std::string escapeJsonString(const std::string& str) {
    std::string out;
    for (char c : str) {
        if (c == '"') {
            out += "\\\"";
        } else if (c == '\\') {
            out += "\\\\";
        } else {
            out += c;
        }
    }
    return out;
}

static std::string getImmediateFolderName(const std::string& fullPath) {
    auto lastSlash = fullPath.find_last_of('/');
    if (lastSlash == std::string::npos) {
        return "root";
    }
    std::string dirPath = fullPath.substr(0, lastSlash);
    auto prevSlash = dirPath.find_last_of('/');
    if (prevSlash == std::string::npos) {
        return dirPath;
    }
    return dirPath.substr(prevSlash + 1);
}

int main() {
    const std::string treeJsonFile = "tree_response.json";
    const std::string outputFile = outputname;

    // Empty string ("") scans the entire repository tree
    const std::string targetPrefix = filepath;

    const std::string owner = "i-Pulp";
    const std::string repo = "i-pulp.github.io";

    // Match this commitSha to the tree in tree_response.json, or set useBranchRef = true
    const std::string commitSha = "93e56dea2bb6cc124d0a6d2684477214a6381f9e";
    const std::string branchName = "main";
    const bool useBranchRef = false;
    const std::string urlRef = useBranchRef ? branchName : commitSha;

    std::ifstream in(treeJsonFile);
    if (!in.is_open()) {
        std::cerr << "Error: Could not open " << treeJsonFile << "\n";
        return 1;
    }

    std::stringstream buffer;
    buffer << in.rdbuf();
    std::string content = buffer.str();

    // Matches blob objects with "path" and "type": "blob" in any field order within the object
    std::regex objRegex("\\{[^{}]*\"type\"\\s*:\\s*\"blob\"[^{}]*\\}");
    std::regex pathRegex("\"path\"\\s*:\\s*\"([^\"]+)\"");

    // Maps group key (immediate folder name) -> list of image paths
    std::map<std::string, std::vector<std::string>> groupedImages;

    std::sregex_iterator objIt(content.begin(), content.end(), objRegex);
    std::sregex_iterator objEnd;

    for (; objIt != objEnd; ++objIt) {
        std::string objStr = (*objIt)[0].str();
        std::smatch pathMatch;
        if (!std::regex_search(objStr, pathMatch, pathRegex)) {
            continue;
        }

        std::string fullPath = pathMatch[1].str();
        if (!targetPrefix.empty() && fullPath.rfind(targetPrefix, 0) != 0) {
            continue;
        }

        auto slashPos = fullPath.find_last_of('/');
        std::string fileName = (slashPos == std::string::npos)
                                   ? fullPath
                                   : fullPath.substr(slashPos + 1);

        if (!hasImageExtension(fileName)) {
            continue;
        }

        std::string folderId = getImmediateFolderName(fullPath);
        groupedImages[folderId].push_back(fullPath);
    }

    if (groupedImages.empty()) {
        std::cerr << "No image files found in " << treeJsonFile << "\n";
        return 1;
    }

    std::ofstream out(outputFile);
    if (!out.is_open()) {
        std::cerr << "Error: Could not open " << outputFile << "\n";
        return 1;
    }

    size_t totalImages = 0;
    bool firstGroup = true;

    out << "[\n";

    for (auto& kv : groupedImages) {
        const std::string& folderId = kv.first;
        auto& paths = kv.second;
        std::sort(paths.begin(), paths.end());
        totalImages += paths.size();

        if (!firstGroup) {
            out << ",\n";
        }
        firstGroup = false;

        std::string safeId = escapeJsonString(folderId);

        out << "  {\n";
        out << "    \"id\": \"" << safeId << "\",\n";
        out << "    \"title\": \"?????\",\n";
        out << "    \"price\": \"₹?????\",\n";
        out << "    \"description\": \"?????\",\n";
        out << "    \"amazonLink\": \"?????\",\n";
        out << "    \"link\": \"template_buy.html?category=women_accessories&prod=" << safeId << "\",\n";
        out << "    \"outOfStock\": false,\n";
        out << "    \"comingSoon\": false,\n";
        out << "    \"images\": [\n";

        for (size_t i = 0; i < paths.size(); ++i) {
            std::string url = "https://raw.githubusercontent.com/" + owner + "/" +
                              repo + "/" + urlRef + "/" + encodeUrlPath(paths[i]);
            out << "      {\n";
            out << "        \"src\": \"" << escapeJsonString(url) << "\"\n";
            out << "      }";
            if (i + 1 < paths.size()) {
                out << ",";
            }
            out << "\n";
        }

        out << "    ]\n";
        out << "  }";
    }

    out << "\n]\n";
    std::cout << "Extracted " << totalImages << " images across "
              << groupedImages.size() << " folders into " << outputFile << "\n";
    return 0;
}
