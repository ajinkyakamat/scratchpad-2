#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <ranges>
#include <span>
#include <vector>

constexpr int INF = INT32_MAX / 4;  // A big value to signify infinity

class Solution {
public:
    int coin_change(std::vector<int>& coins, int amount) {
        memo = std::vector<int>(amount + 1, -2);
        return dfs(amount, coins);
    }
    
private:
    std::vector<int> memo;  // memoization; memo[i] = fewest number of coins needed to make up `i` amount of money
    
    // Returns how many coins you need to get `remaining` amount of money
    int dfs(const int remaining, const std::vector<int>& coins) {
        if (remaining < 0) {
            return -1;  // return -1 to signify this branch is a dead-end
        }
        
        if (remaining == 0) {
            return 0;
        }
        
        if (memo[remaining] != -2) {
            return memo[remaining];
        }

        int best = INF;
        for (int i = 0; i < coins.size(); i++) {
            const int ithCoinUsage = dfs(remaining-coins[i], coins);
            best = std::min(best, (ithCoinUsage != -1 ? ithCoinUsage : INF) + 1);
        }
        memo[remaining] = (best != INF) ? best : -1;

        return memo[remaining];
    }
};

int main() {
    Solution solution;
    
    std::vector<int> coins = {1, 2, 5};
    assert(solution.coin_change(coins, 11) == 3);
}