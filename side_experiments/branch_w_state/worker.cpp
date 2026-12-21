#include <chrono>
#include <iostream>
#include <map>
#include <thread>
#include <random>

#include "abstract_experiment.h"
#include "action_node.h"
#include "branch_node.h"
#include "constants.h"
#include "globals.h"
#include "minesweeper.h"
#include "scope.h"
#include "scope_node.h"
#include "solution.h"
#include "solution_helpers.h"
#include "solution_wrapper.h"

using namespace std;

int seed;

default_random_engine generator;

int main(int argc, char* argv[]) {
	if (argc != 3) {
		cout << "Usage: ./worker [path] [filename]" << endl;
		exit(1);
	}
	string path = argv[1];
	string filename = argv[2];

	cout << "Starting..." << endl;

	seed = (unsigned)time(NULL);
	srand(seed);
	generator.seed(seed);
	cout << "Seed: " << seed << endl;

	ProblemType* problem_type = new TypeMinesweeper();

	SolutionWrapper* solution_wrapper = new SolutionWrapper(
		path, filename);

	auto start_time = chrono::high_resolution_clock::now();

	while (!solution_wrapper->is_done()) {
		int starting_timestamp = solution_wrapper->solution->timestamp;

		while (true) {
			auto curr_time = chrono::high_resolution_clock::now();
			auto time_diff = chrono::duration_cast<chrono::seconds>(curr_time - start_time);
			if (time_diff.count() >= 20) {
				start_time = curr_time;

				cout << "a" << endl;
			}

			Problem* problem = problem_type->get_problem();
			solution_wrapper->problem = problem;

			vector<double> obs = problem->get_observations();

			solution_wrapper->experiment_init(obs);

			while (true) {
				pair<bool,int> next = solution_wrapper->experiment_step(obs);
				if (next.first) {
					break;
				} else {
					problem->perform_action(next.second);
				}

				obs = problem->get_observations();
			}

			double target_val = problem->score_result();
			target_val -= 0.0001 * solution_wrapper->num_actions;

			solution_wrapper->experiment_end(target_val);

			delete problem;

			int ending_timestamp = solution_wrapper->solution->timestamp;
			if (ending_timestamp != starting_timestamp) {
				break;
			}
		}

		solution_wrapper->save(path, filename);
	}

	for (int s_index = 0; s_index < (int)solution_wrapper->solution->scopes.size(); s_index++) {
		clean_scope(solution_wrapper->solution->scopes[s_index],
					solution_wrapper);
	}
	solution_wrapper->clean_scopes();
	solution_wrapper->save(path, filename);

	delete problem_type;
	delete solution_wrapper;

	cout << "Done" << endl;
}
