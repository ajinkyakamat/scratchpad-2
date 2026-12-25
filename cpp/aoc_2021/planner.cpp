#include <climits>
#include <cstddef>
#include <cstdlib>
#include <cstdlib>
#include <iostream>
#include <queue>
#include <set>
#include <unordered_set>
#include <queue>
#include <vector>

double d;

class DijkstraSearch {
public:


    struct Node {


        double & cost() {
            return d;
        }

        double & heuristic() {
            return d;
        }

        constexpr bool operator==(Node const & t) const {
            return true;
        }

        struct Compare {
            constexpr bool operator()(Node const &, Node const &) const {
                return true;
            }
        };

        struct Hash {
            constexpr std::size_t operator()(Node const &) const {
                return 0;
            }
        };
    };


    using Closed = std::unordered_set<Node, Node::Hash>;
    using Open = std::priority_queue<Node, std::vector<Node>, Node::Compare>;

    void search() {

        auto goal = Node{};
        
        auto open = Open{};
        auto closed = Closed{};

        while(!open.empty()) {
            
            auto current = std::move(open.top());
            open.pop();

            if (should_terminate(current)) {
                std::cout << "Path Found" << std::endl;
                return;
            }

            for(auto neighbor : compute_neighbors(current)) {

                if(is_valid(neighbor)) {
                    continue;
                }

                neighbor.cost() = current.cost() + compute_cost(neighbor, current);
                neighbor.heuristic() = compute_heuristic(neighbor, goal);
                open.push(neighbor);
            }

            closed.insert(std::move(current));
        }
    }

    bool should_terminate(Node const &) {
        return false;
    }

    std::vector<Node> compute_neighbors(Node const &) {
        return {};
    }

    double compute_cost(Node const &, Node const &) {
        return 1.0;
    }

    double compute_heuristic(Node const &, Node const &) {
        return 1.0;
    }

    bool is_valid(Node const &) {
        return false;
    }

private:



};

using namespace std;

vector<int> dijkstra(vector<vector<pair<int,int>>>& adj, int src) {

    int V = adj.size();

    // Min-heap (priority queue) storing pairs of (distance, node)
    priority_queue<pair<int, int>, vector<pair<int, int>>, greater<pair<int, int>>> pq;

    vector<int> dist(V, INT_MAX);

    // Distance from source to itself is 0
    dist[src] = 0;
    pq.emplace(0, src);

    // Process the queue until all reachable vertices are finalized
    while (!pq.empty()) {
        auto top = pq.top();
        pq.pop();

        int d = top.first;  
        int u = top.second; 

        // If this distance not the latest shortest one, skip it
        if (d > dist[u])
            continue;

        // Explore all neighbors of the current vertex
        for (auto &p : adj[u]) {
            int v = p.first; 
            int w = p.second; 

            // If we found a shorter path to v through u, update it
            if (dist[u] + w < dist[v]) {
                dist[v] = dist[u] + w;   
                pq.emplace(dist[v], v);
            }
        }
    }

    // Return the final shortest distances from the source
    return dist;
}

int main(int argc, char const *argv[]) {




    return EXIT_SUCCESS;
}


