#include "predict_experiment.h"

#include <algorithm>
#include <iostream>

#include "action_node.h"
#include "branch_node.h"
#include "constants.h"
#include "globals.h"
#include "network.h"
#include "noop_node.h"
#include "scope.h"
#include "scope_node.h"
#include "solution.h"
#include "solution_helpers.h"
#include "solution_wrapper.h"

using namespace std;

#if defined(MDEBUG) && MDEBUG
const int PREDICT_CYCLE_NUM_TRIES = 2;
#else
const int PREDICT_CYCLE_NUM_TRIES = 10;
#endif /* MDEBUG */

void PredictExperiment::train_existing_check_activate(
		vector<double>& obs,
		PredictExperimentHistory* history,
		SolutionWrapper* wrapper) {
	history->state_histories.push_back(wrapper->states.back());
	history->obs_histories.push_back(obs);
	history->scope_histories.push_back(wrapper->scope_histories.back());
}

void PredictExperiment::train_existing_backprop(
		double target_val,
		PredictExperimentHistory* history,
		SolutionWrapper* wrapper) {
	for (int i_index = 0; i_index < (int)history->scope_histories.size(); i_index++) {
		this->existing_state_histories.push_back(history->state_histories[i_index]);
		this->existing_obs_histories.push_back(history->obs_histories[i_index]);
		if (this->is_signal) {
			this->existing_target_val_histories.push_back(history->scope_histories[i_index]->score_signal);
		} else {
			double improvement = target_val - history->scope_histories[i_index]->start_score;
			this->existing_target_val_histories.push_back(improvement);
		}

		this->start_score_histories.push_back(history->scope_histories[i_index]->start_score);
	}

	this->state_iter++;
	if (this->state_iter >= TRAIN_EXISTING_NUM_DATAPOINTS) {
		this->existing_score_network = new Network(NUM_STATES,
												   wrapper->solution->num_obs);
		double score_hidden_1_average_max_update = 0.0;
		double score_hidden_2_average_max_update = 0.0;
		double score_hidden_3_average_max_update = 0.0;
		double score_output_average_max_update = 0.0;

		uniform_int_distribution<int> sample_distribution(0, this->existing_obs_histories.size()-1);
		for (int iter_index = 0; iter_index < TRAIN_EXISTING_ITERS; iter_index++) {
			int sample_index = sample_distribution(generator);

			this->existing_score_network->activate(this->existing_state_histories[sample_index],
												   this->existing_obs_histories[sample_index]);
			double score_error = this->existing_target_val_histories[sample_index] - this->existing_score_network->output->acti_vals[0];
			this->existing_score_network->init_backprop(
				score_error,
				score_hidden_1_average_max_update,
				score_hidden_2_average_max_update,
				score_hidden_3_average_max_update,
				score_output_average_max_update);
		}

		bool predict_success = false;
		for (int i_index = 0; i_index < PREDICT_CYCLE_NUM_TRIES; i_index++) {
			bool is_success = predict_cycle();
			if (is_success) {
				predict_success = true;
				break;
			}
		}
		if (predict_success) {
			if (this->base_network != NULL) {
				delete this->base_network;
			}
			this->base_network = new Network(NUM_STATES,
											 this->existing_obs_histories[0].size());
			double hidden_1_average_max_update = 0.0;
			double hidden_2_average_max_update = 0.0;
			double hidden_3_average_max_update = 0.0;
			double output_average_max_update = 0.0;

			uniform_int_distribution<int> sample_distribution(0, this->existing_obs_histories.size()-1);
			for (int iter_index = 0; iter_index < TRAIN_EXISTING_ITERS; iter_index++) {
				int rand_index = sample_distribution(generator);

				this->base_network->activate(this->existing_state_histories[rand_index],
											 this->existing_obs_histories[rand_index]);
				double error = this->start_score_histories[rand_index] - this->base_network->output->acti_vals[0];
				this->base_network->init_backprop(
					error,
					hidden_1_average_max_update,
					hidden_2_average_max_update,
					hidden_3_average_max_update,
					output_average_max_update);
			}

			this->sum_vals = 0.0;

			this->state = PREDICT_EXPERIMENT_STATE_MEASURE;
			this->state_iter = 0;
		} else {
			int experiment_index = this->experiment_index;

			delete this;

			wrapper->experiment_iters[experiment_index]++;
			if (wrapper->experiment_iters[experiment_index] >= EXPERIMENT_REFRESH_NUM_ITERS) {
				for (int s_index = 0; s_index < (int)wrapper->solution->scopes.size(); s_index++) {
					Scope* scope = wrapper->solution->scopes[s_index];
					for (map<int, AbstractNode*>::iterator it = scope->nodes.begin();
							it != scope->nodes.end(); it++) {
						switch (it->second->type) {
						case NODE_TYPE_NOOP:
							{
								NoopNode* noop_node = (NoopNode*)it->second;
								for (int e_index = (int)noop_node->experiments.size()-1; e_index >= 0; e_index--) {
									if (noop_node->experiments[e_index]->experiment_index == experiment_index) {
										delete noop_node->experiments[e_index];
									}
								}
							}
							break;
						case NODE_TYPE_ACTION:
							{
								ActionNode* action_node = (ActionNode*)it->second;
								for (int e_index = (int)action_node->experiments.size()-1; e_index >= 0; e_index--) {
									if (action_node->experiments[e_index]->experiment_index == experiment_index) {
										delete action_node->experiments[e_index];
									}
								}
							}
							break;
						case NODE_TYPE_SCOPE:
							{
								ScopeNode* scope_node = (ScopeNode*)it->second;
								for (int e_index = (int)scope_node->experiments.size()-1; e_index >= 0; e_index--) {
									if (scope_node->experiments[e_index]->experiment_index == experiment_index) {
										delete scope_node->experiments[e_index];
									}
								}
							}
							break;
						case NODE_TYPE_BRANCH:
							{
								BranchNode* branch_node = (BranchNode*)it->second;
								for (int e_index = (int)branch_node->original_experiments.size()-1; e_index >= 0; e_index--) {
									if (branch_node->original_experiments[e_index]->experiment_index == experiment_index) {
										delete branch_node->original_experiments[e_index];
									}
								}
								for (int e_index = (int)branch_node->branch_experiments.size()-1; e_index >= 0; e_index--) {
									if (branch_node->branch_experiments[e_index]->experiment_index == experiment_index) {
										delete branch_node->branch_experiments[e_index];
									}
								}
							}
							break;
						}
					}
				}
				wrapper->experiment_iters[experiment_index] = 0;
			}
		}
	}
}
