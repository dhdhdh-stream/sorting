#include "wrapper.h"

using namespace std;

void Wrapper::experiment_init(vector<double> obs) {

}

void Wrapper::experiment_step(int action,
							  vector<double> obs) {


	double misguess = calc_misguess();
	this->sum_misguess += misguess;
	this->count++;

	save_obs(obs);

	
}
