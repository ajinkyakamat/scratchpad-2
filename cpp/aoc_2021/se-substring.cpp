// Source - https://codereview.stackexchange.com/q/301903
// Posted by Tobias, modified by community. See post 'Timeline' for change history
// Retrieved 2026-04-19, License - CC BY-SA 4.0

#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <algorithm>
#include <iostream>
#include <unordered_map>
#include <string_view>

std::map<uint32_t, std::vector<std::string>> substringMap = {
    {1, {
        "[8A]",
        "[UKE]"
    }},
    {2, {
        "[Dings da]",
        "[DingsBums]"
    }},
    {3, {
        "[GF]",
        "[MOD]",
        "[MOD3]",
        "[MOD6]"
    }},
    {4, {
        "[Weiss]",
        "[Rot]",
        "[Orange-Blau]"
    }}
};

std::unordered_map<std::string_view, std::size_t> substring_to_group = {
        {"[8A]", 0},
        {"[UKE]", 0},
        {"[Dings da]", 1},
        {"[DingsBums]", 1},
        {"[GF]", 2},
        {"[MOD]", 2},
        {"[MOD3]", 2},
        {"[MOD6]", 2},
        {"[Weiss]", 3},
        {"[Rot]", 3},
        {"[Orange-Blau]", 3}
};

bool sort_substring_vector(std::vector<std::string> & vector) {
    
}

uint32_t sortSubstringVector(std::vector<std::string> & substringVector) {
    uint32_t isValidStatusCode = 0;
    std::set<uint32_t> seenSet = {};
    std::map<std::string, uint32_t> sortMap = {};
    for (auto const & e1 : substringVector) {
        bool notFound = true;
        for (auto const & e2 : substringMap) {
            for (auto const & e3 : e2.second) {
                if (e1 == e3) {
                    notFound = false;
                    if (seenSet.count(e2.first)) {
                        isValidStatusCode |= 1;
                    } else {
                        seenSet.insert(e2.first);
                    }
                    if (sortMap.count(e1)) {
                        isValidStatusCode |= 2;
                    } else {
                        sortMap.insert({e1, e2.first});
                    }
                }
            }
        }
        if (notFound) {
            isValidStatusCode |= 4;
        }
    }
    std::sort(substringVector.begin(), substringVector.end(), [&](auto const & a, auto const & b) {
        if (isValidStatusCode == 0 || (sortMap.count(a) && sortMap.count(b))) {
            return sortMap[a] < sortMap[b];
        }
        return sortMap.count(a) != 0;
    });
    return isValidStatusCode;
}

void splitStringIntoVector(std::string s, std::vector<std::vector<std::string>> & vs) {
    std::string delimiter = "][";
    size_t pos = 0;
    std::string token;
    std::vector<std::string> v;
    while ((pos = s.find(delimiter)) != std::string::npos) {
        token = s.substr(0, pos);
        if (v.empty()) {
            v.push_back(token + "]");
        } else {
            v.push_back("[" + token + "]");
        }
        s.erase(0, pos + delimiter.length());
    }
    v.push_back("[" + s);
    vs.push_back(v);
}

int main() {
    std::vector<std::vector<std::string>> vs;
    splitStringIntoVector("[8A][Dings da][Orange-Blau]", vs);
    splitStringIntoVector("[MOD][Weiss][UKE]", vs);
    splitStringIntoVector("[GF][MOD3][Dings da]", vs);
    splitStringIntoVector("[MOD][Black][UKE]", vs);
    for (auto & v : vs) {
        for (const auto & e : v) {
            std::cout << e << ", ";
        }
        std::cout << " -> " << sortSubstringVector(v) << " -> ";
        for (const auto & e : v) {
            std::cout << e << ", ";
        }
        std::cout << std::endl;
    }
    return 0;
}
