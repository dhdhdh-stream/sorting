#include "explore_experiment.h"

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

void ExploreExperiment::train_existing_check_activate(
		vector<double>& obs,
		ExploreExperimentHistory* history,
		SolutionWrapper* wrapper) {
	history->state_histories.push_back(wrapper->states.back());
	history->obs_histories.push_back(obs);
	history->scope_histories.push_back(wrapper->scope_histories.back());
}

void ExploreExperiment::train_existing_backprop(
		double target_val,
		ExploreExperimentHistory* history,
		SolutionWrapper* wrapper) {
	for (int i_index = 0; i_index < (int)history->scope_histories.size(); i_index++) {
		this->sum_start_scores += history->scope_histories[i_index]->start_score;

		this->existing_state_histories.push_back(history->state_histories[i_index]);
		this->existing_obs_histories.push_back(history->obs_histories[i_index]);
		if (this->is_signal) {
			this->existing_target_val_histories.push_back(history->scope_histories[i_index]->score_signal);
		} else {
			double improvement = target_val - history->scope_histories[i_index]->start_score;
			this->existing_target_val_histories.push_back(improvement);
		}
	}

	this->state_iter++;
	if (this->state_iter >= TRAIN_EXISTING_NUM_DATAPOINTS) {
		this->constant = this->sum_start_scores / (double)this->existing_state_histories.size();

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

		double average_instances_per_hit;
		switch (this->node_context->type) {
		case NODE_TYPE_NOOP:
			{
				NoopNode* noop_node = (NoopNode*)this->node_context;
				average_instances_per_hit = noop_node->average_instances_per_hit;
			}
			break;
		case NODE_TYPE_ACTION:
			{
				ActionNode* action_node = (ActionNode*)this->node_context;
				average_instances_per_hit = action_node->average_instances_per_hit;
			}
			break;
		case NODE_TYPE_SCOPE:
			{
				ScopeNode* scope_node = (ScopeNode*)this->node_context;
				average_instances_per_hit = scope_node->average_instances_per_hit;
			}
			break;
		default:
		// case NODE_TYPE_BRANCH:
			{
				BranchNode* branch_node = (BranchNode*)this->node_context;
				if (this->is_branch) {
					average_instances_per_hit = branch_node->branch_average_instances_per_hit;
				} else {
					average_instances_per_hit = branch_node->original_average_instances_per_hit;
				}
			}
			break;
		}
		uniform_int_distribution<int> until_distribution(1, 2 * average_instances_per_hit);
		this->num_instances_until_target = until_distribution(generator);

		this->state = EXPLORE_EXPERIMENT_STATE_EXPLORE;
		this->state_iter = 0;
	}
}
