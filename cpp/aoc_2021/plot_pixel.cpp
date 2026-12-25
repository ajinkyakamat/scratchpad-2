#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <vector>

std::vector<std::vector<double>> writeVectorToMatrix(std::vector<double> f, double a, double b, int height) {
    
    int n = f.size();
    auto plot = std::vector<std::vector<double>>{static_cast<std::size_t>(n), std::vector<double>(height)};

    int thickness = 4; // thickness in pixels
    double scale = (height - 1.) / (b - a); // scale such that values of f from [a,b] -> {0,...,height-1}

    for (int i = 0; i < n; ++i) {

        double jnow = f[i] * scale - a * scale; // j  when j=f(i) in pixels
        double newt = 1000.; //2.*thickness* sqrt(1. + max(pow(scale * (f[min(i + 1, n - 1)] - f[i]), 2.), pow(scale * (f[i] - f[max(0, i - 1)]), 2.))); // slope corrected t
        for (
            int j = std::clamp((int)std::floor(jnow - newt), 0, height - 1);
            j <= std::clamp((int)std::ceil(jnow + newt), 0, height - 1);
            ++j
        ){
            double py = j + a * scale;// center
            double value = 0.;
            int k = i - thickness;
            int ux = k;
            double uy = f[std::clamp(k, 0, n - 1)] * scale;
            while ((k += 1) <= thickness + i) {
                int bx = k - ux;
                double by = f[std::clamp(k, 0, n-1)] * scale - uy;
                double c = std::clamp(((i - ux) * bx + (py - uy) * by) / (bx * bx + by * by), 0., 1.);
                double qx = i - ux - bx * c;
                double qy = py - uy - by * c;
                value = std::max(value, thickness - sqrt(qx * qx + qy * qy)); // AA+line seg distance
                ux += bx;
                uy += by;
            }  
            plot[i][j] = std::min(1., value);
        }
    }
    return plot;
}

std::vector<std::vector<std::uint8_t>> plot(std::vector<double> const & y, double x_begin, double x_end, int height) {

    auto const width = y.size();
    assert(height > 0);

    auto x_scale = x_end - x_begin;
    assert(x_scale > 0);

    auto canvas = std::vector<std::vector<std::uint8_t>>(
        static_cast<std::size_t>(width), std::vector<std::uint8_t>(static_cast<std::size_t>(height), 0)
    );

    for(auto i = std::size_t{0}; i < width; ++i) {
        auto& column = canvas[i];
        auto& row = column[i];
    }

    return canvas;
}

int main(){
    std::vector<double> f(700, 0.); // example
    for (int i = 0; i < f.size(); i++) {
        f[i] = .9 * cos(9. * i/200.);
    }
    writeVectorToMatrix(f, -1, 1, 400); // in [-1,1]
}
