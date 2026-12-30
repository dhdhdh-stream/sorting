#include "wrapper.h"

using namespace std;



double Wrapper::get_mem_helper(int x,
							   int y) {
	map<int, map<int, pair<double,int>>>::iterator x_it = this->data.find(x);
	if (x_it == this->data.end()) {
		return 0.0;
	} else {
		map<int, pair<double,int>>::iterator y_it = x_it->second.find(y);
		if (y_it == x_it->second.end()) {
			return 0.0;
		} else {
			return y_it->second;
		}
	}
}

vector<double> Wrapper::get_mem(int x,
								int y) {
	vector<double> state;
	for (int x_index = -PROCESS_WINDOW; x_index <= PROCESS_WINDOW; x_index++) {
		for (int y_index = -PROCESS_WINDOW; y_index <= PROCESS_WINDOW; y_index++) {
			state.push_back(get_mem_helper(x + x_index,
										   y + y_index));
		}
	}
	return state;
}

double Wrapper::calc_misguess(vector<double>& obs) {
	double sum_misguess = 0.0;

	int dimensions = 2 * CAPTURE_WINDOW + 1;
	int diff = CAPTURE_WINDOW - PROCESS_WINDOW;
	for (int x_index = diff; x_index < dimensions - diff; x_index++) {
		for (int y_index = diff; y_index < dimensions - diff; y_index++) {
			int x = this->curr_x - CAPTURE_WINDOW + x_index;
			int y = this->curr_y - CAPTURE_WINDOW + y_index;
			double mem_val = get_mem_helper(x, y);
			double obs_val = obs[dimensions * y_index + x_index];
			sum_misguess += (obs_val - mem_val) * (obs_val - mem_val);
		}
	}

	return sum_misguess;
}

void Wrapper::save_obs_helper(int x,
							  int y,
							  double obs) {
	map<int, map<int, pair<double,int>>>::iterator x_it = this->data.find(x);
	if (x_it == this->data.end()) {
		x_it = this->data.insert({x, map<int, pair<double,int>>()}).first;
	}

	x_it->second[y] = {obs, -1};
}

void Wrapper::save_obs(vector<double>& obs) {
	int dimensions = 2 * CAPTURE_WINDOW + 1;
	for (int x_index = 0; x_index < dimensions; x_index++) {
		for (int y_index = 0; y_index < dimensions; y_index++) {
			int x = this->curr_x - CAPTURE_WINDOW + x_index;
			int y = this->curr_y - CAPTURE_WINDOW + y_index;
			save_obs_helper(x,
							y,
							obs[dimensions * y_index + x_index]);
		}
	}
}

void Wrapper::update_mem_helper(int x,
								int y,
								double val,
								int priority) {
	map<int, map<int, pair<double,int>>>::iterator x_it = this->data.find(x);
	if (x_it == this->data.end()) {
		x_it = this->data.insert({x, map<int, pair<double,int>>()}).first;
	}

	map<int, pair<double,int>>::iterator y_it = x_it->second.find(y);
	if (y_it == x_it->second.end()) {
		x_it->second[y] = {val, priority};
	} else {
		if (y_it->second.second < priority) {
			y_it->second = {val, priority};
		}
	}
}

void Wrapper::update_mem(vector<double>& vals,
						 int priority) {
	int dimensions = 2 * CAPTURE_WINDOW + 1;
	for (int x_index = 0; x_index < dimensions; x_index++) {
		for (int y_index = 0; y_index < dimensions; y_index++) {
			int x = this->update_x_contexts.back() - CAPTURE_WINDOW + x_index;
			int y = this->update_y_contexts.back() - CAPTURE_WINDOW + y_index;
			update_mem_helper(x,
							  y,
							  vals[dimensions * y_index + x_index],
							  priority);
		}
	}
}
