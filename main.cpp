//
//  main.cpp
//  Seals_2
//
//  Created by Thijs Janzen on 01/09/2025.
//

#include <iostream>
#include <fstream>


enum status {colony, traveling, foraging, left_simulation};
enum nursing_type {no_nursing, own_pup, allo_pup};

struct parameters {
    const int max_t = 100;
    const double M = 40;
    double EQ = 40; // environmental quality
    
    
    const double R_a = 50;
    const double R_0 = 200;
    
    const size_t num_mothers = 100;
    
    const double m_s = 2.0 * pow(M, 0.57);
    const double m_a = 0.5 * pow(M, 0.87);
            
    
    const double R_max = 3.3 * pow(M, 1.2);
    
    const double ADL = 0.5 * pow(M, 0.25);
    
    const double starvation_threshold = 3.7 * pow(M, 0.3);
    int exponent = 10; // lower value indicates higher starvation effect.
    
    const double base_pup_mortality = 0.001;
    
    
    const double alpha = ADL * EQ;
    
    const double gamma = (alpha - m_s) / R_max; // from equation 8
    
    const double beta = 5 * pow(M, -0.8);
    
    const double pup_finding_prob = 1.0;
    
    int seed = -1;
    
    const size_t travel_time = 1;
    const double mean_forage = 6;
    const double sd_forage = 1;
    
    bool allonursing = true;
};


#include "rnd_j.h"

struct pup {
    size_t days_since_fed;
    const size_t mother_index;
    bool alive;
    
    pup(size_t index) : mother_index(index) {
        days_since_fed = 0;
        alive = true;
    }
    
    void update(rnd_j& rnd,
                const parameters& p) {
        if (alive) {
            if (rnd.uniform() < p.base_pup_mortality) {
                alive = false;
                return;
            }
            
            days_since_fed++;
            auto prob_starvation = get_starvation_rate(p);
            if (rnd.uniform() < prob_starvation) {
                alive = false;
            }
        }
    }
    
    double get_starvation_rate(const parameters& p) {
        auto k = std::log(2) * 1.0 / (std::pow(p.starvation_threshold, p.exponent));
        auto sr = std::exp(k * pow(days_since_fed, p.exponent)) - 1;
        return sr;
    }
};

struct mother {
    double R;
    int days_foraging;
    int days_traveling;
    
    status current_status;
    
    const size_t pup_index;
    bool found_pup;
    bool pup_alive;
    
    nursing_type nursing_type_;
    
    mother(size_t index,
           const parameters& p) :
                pup_index(index) {
        R = p.R_0;
        current_status = colony;
        found_pup = true;
        pup_alive = true;
    }
    
    void update(std::vector<pup>& pups,
                std::vector<size_t>& lonely_pups,
                rnd_j& rnd,
                const parameters& p) {
        nursing_type_ = no_nursing;
        switch(current_status) {
            case colony: feed_pup(pups, lonely_pups, p, rnd); break;
            case traveling: travel(p); break;
            case foraging: forage(p); break;
            case left_simulation: break;
        }
    }
    
    void travel(const parameters& p) {
        days_traveling--;
        R -= p.m_s;
        if (days_traveling <= 0) {
            if (R < p.R_a) {
                current_status = foraging;
            } else {
                current_status = colony;
                // upon arrival, they have not found their pup yet.
                found_pup = false;
            }
        }
    }
    
    void forage(const parameters& p) {
        R += p.alpha - p.gamma * R - p.m_s;
        days_foraging--;
        if (days_foraging <= 0) {
            current_status = traveling;
            days_traveling = p.travel_time;
        }
    }
    
    void feed_pup(std::vector<pup>& pups,
                  std::vector<size_t>& lonely_pups,
                  const parameters& p,
                  rnd_j& rnd) {
        if (!found_pup) find_pup(rnd, pups, p);
        
        // feeding your own pup
        if (found_pup && pups[ pup_index].alive) {
            R -= p.beta * R;
            pups[ pup_index ].days_since_fed = 0;
            nursing_type_ = own_pup;
        } else {
            // pick a random pup
            if (p.allonursing == true) {
                if (!lonely_pups.empty()) {
                    size_t index = rnd.random_number(lonely_pups.size());
                    size_t lonely_pup_index = lonely_pups[index];
                    
                    R -= p.beta * R;
                    pups[ lonely_pup_index ].days_since_fed = 0;
                    
                    // remove lonely pup for future use
                    lonely_pups[ index ] = lonely_pups.back();
                    lonely_pups.pop_back();
                    nursing_type_ = allo_pup;
                }
            }
        }
        
        R -= p.m_a; // metabolic rate ashore
        
        if (R <= p.R_a) {
            
            if (pup_alive == false) {
                // they leave the simulation once theyr each low energy and don't have an alive pup anymore.
                current_status = left_simulation;
                return;
            }
            
            // start traveling
            current_status = traveling;
            days_traveling = p.travel_time;
            days_foraging = rnd.draw_forage_time();
        }
    }
    
    void find_pup(rnd_j& rndgen,
                  const std::vector<pup>& pups,
                  const parameters& p) {
        // they only search if they haven't found their pup already.
        if (found_pup == true) return;
        
        pup_alive = pups[pup_index].alive;
        
        if (rndgen.uniform() < p.pup_finding_prob && pup_alive == true) {
            found_pup = true;
        } else {
            found_pup = false;
        }
    }
};



struct simulation {
    std::vector< mother > mothers;
    std::vector< pup > pups;
    parameters params;
    rnd_j rnd;
    
    size_t nursing_events;
    size_t allonursing_events;
    
    simulation() {
        rnd = rnd_j(params);
    }
    
    
    void initialize() {
        mothers.clear();
        pups.clear();
        for (size_t i = 0; i < params.num_mothers; ++i) {
            mothers.push_back(mother(i, params));
            pups.push_back(pup(i));
        }
    }
    
    void simulate(size_t r) {
        std::ofstream indivfile("indiv.txt", std::ios::app);
        std::ofstream sumfile("summary.txt", std::ios::app);
        
        
        std::vector<size_t> indices(mothers.size());
        std::iota(indices.begin(), indices.end(), 0);
        
        for (size_t t = 0; t < params.max_t; ++t) {
            
            int num_pups_alive = 0;
            for (const auto& i : pups) {
                num_pups_alive += i.alive;
            }
            size_t cnt = 0;
            for (const auto& i : mothers) {
                indivfile << r << " " << cnt << " " << t << " " << i.R << " " << params.allonursing << "\n";
                cnt++;
            }
            
            sumfile << params.allonursing << " " << params.exponent << " " << r
                    << " " << t << " " << num_pups_alive << " " << nursing_events << " " << allonursing_events << "\n";
            
            // record all lonely pups
            std::vector<size_t> lonely_pups;
            for (size_t i = 0; i < pups.size(); ++i) {
                auto m_index = pups[i].mother_index;
                if (mothers[m_index].current_status != colony) {
                    lonely_pups.push_back(i);
                }
            }
            
            // update state of the simulation:
            
            std::shuffle(indices.begin(), indices.end(), rnd.rndgen);
            
            nursing_events = allonursing_events = 0;
            
            for (const auto& i : indices) {
                mothers[i].update(pups, lonely_pups, rnd, params);
                if (mothers[i].nursing_type_ != no_nursing) nursing_events++;
                if (mothers[i].nursing_type_ == allo_pup  ) allonursing_events++;
            }
            
            for (auto& i : pups) {
                i.update(rnd, params);
                num_pups_alive += i.alive;
            }
        }
        indivfile.close();
        sumfile.close();
    }
    
};

int main(int argc, const char * argv[]) {
    std::ofstream outfile("indiv.txt");
    outfile.close();
    
    std::ofstream sumfile("summary.txt");
    sumfile.close();
    
    
  for (int expon = 2; expon <= 40; expon +=2) {
      std::cout << expon << "\n";
    for (int r = 0; r < 100; ++r) {
            simulation sim;
            sim.params.exponent = expon;
            sim.initialize();
            sim.simulate(r);
        }
        //}
    }
    return 0;
}
