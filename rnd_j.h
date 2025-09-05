//
//  rnd_j.h
//  Seals_2
//
//  Created by Thijs Janzen on 01/09/2025.
//
#include <random>

class rnd_j {
public:
    std::mt19937 rndgen;

    rnd_j(const parameters& p) {
        
        if (p.seed < 0) {
            std::random_device rd;
            std::mt19937 rndgen_t(rd());
            
            rndgen = rndgen_t;
        } else {
            std::mt19937 rndgen_t(p.seed);
            rndgen = rndgen_t;
        }
        
        forage_time = std::normal_distribution<double>(p.mean_forage, p.sd_forage);
    }
    
    rnd_j() {
        std::random_device rd;
        std::mt19937 rndgen_t(rd());
        
        rndgen = rndgen_t;
        forage_time = std::normal_distribution<double>(10, 0.0);
    }

    // true or false with 50/50 probability:
    bool flip_coin() {
        return coin_flip(rndgen);
    }

    bool bernouilli(double p) {
        return std::bernoulli_distribution(p)(rndgen);
    }

    int poisson(double o) {
        return std::poisson_distribution<int>(o)(rndgen);
    }

    double uniform_real(double min, double max) {
        return std::uniform_real_distribution<double>(min, max)(rndgen);
    }
    
    double uniform() {
        return unif(rndgen);
    }

    double normalDist(double m, double stdev) {
        return std::normal_distribution<double>(m, stdev) (rndgen);
    }
    
    int draw_forage_time() {
        auto chosen_time = forage_time(rndgen);
        while(chosen_time < 1) chosen_time = forage_time(rndgen);
        return static_cast<int>(chosen_time);
    }

    // picks a random number in [0, n-1], useful when picking randomly from a vector.
    size_t random_number(size_t n) {
        if (n == 1) return 0;
        return std::uniform_int_distribution<>(0, static_cast<int>(n) - 1)(rndgen);
    }

private:
    std::bernoulli_distribution coin_flip = std::bernoulli_distribution(0.5); // we can keep this fixed.
    std::uniform_real_distribution<double> unif = std::uniform_real_distribution<double>(0, 1.0);
    std::normal_distribution<double> forage_time;
};
