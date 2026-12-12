/**
 * - using predict for update and explore can be great
 *   - ...but only if predict's not so bad that it greatly damages existing
 * 
 * - training on both existing and explore pushes away from predicting
 *   - training on existing increases existing score
 *   - training on explore reduces predict score
 */

#include "solution_helpers.h"

#include <iostream>

#include <Eigen/Dense>

#include "action_node.h"
#include "branch_node.h"
#include "constants.h"
#include "globals.h"
#include "obs_network.h"
#include "predict_network.h"
#include "scope.h"
#include "scope_node.h"
#include "score_network.h"
#include "solution.h"
#include "solution_wrapper.h"
#include "transition_network.h"

using namespace std;

#if defined(MDEBUG) && MDEBUG
const int PREDICT_MIN_BATCH_SIZE = 2;
const int PREDICT_BATCH_SIZE = 10;
const int PREDICT_ITERS_PER_BATCH = 2;
#else
const int PREDICT_MIN_BATCH_SIZE = 100;
const int PREDICT_BATCH_SIZE = 1000;
const int PREDICT_ITERS_PER_BATCH = 10;
#endif /* MDEBUG */

void train_predict_helper(Scope* scope,
						  SolutionWrapper* wrapper) {
	uniform_int_distribution<int> sample_distribution(0, scope->batch_scope_histories.size()-1);
	for (int i_index = 0; i_index < PREDICT_ITERS_PER_BATCH; i_index++) {
		int sample_index = sample_distribution(generator);

		ScopeHistory* scope_history = scope->batch_scope_histories[sample_index];

		/**
		 * - predict
		 */
		{
			Eigen::VectorXf state;
			state.resize(NUM_STATES);
			state.setConstant(0.0);

			if (scope_history->outer_node != NULL) {
				scope_history->outer_node->in_network->activate(
					scope_history->outer_state,
					state);
			}

			scope->obs_network->activate(state,
										 scope_history->obs);

			scope->start_score_network->activate(state);

			int explore_index = scope->batch_indexes[sample_index];

			vector<TrainAbstractNodeHistory*> pre_train_node_histories;
			for (int h_index = 0; h_index <= explore_index; h_index++) {
				AbstractNode* node = scope_history->node_histories[h_index]->node;
				node->train_step(scope_history->node_histories[h_index],
								 state,
								 pre_train_node_histories);
			}

			vector<TrainAbstractNodeHistory*> post_train_node_histories;
			if (scope->batch_is_existing[sample_index]) {
				geometric_distribution<int> exit_distribution(0.3);
				int random_index;
				while (true) {
					random_index = exit_distribution(generator);
					if (explore_index+1+random_index <= (int)scope_history->node_histories.size()) {
						break;
					}
				}
				for (int h_index = explore_index+1; h_index < explore_index+1+random_index; h_index++) {
					AbstractNode* node = scope_history->node_histories[h_index]->node;
					switch (node->type) {
					case NODE_TYPE_ACTION:
						{
							ActionNode* action_node = (ActionNode*)node;
							ActionNode* matching_generic_node = scope->generic_action_nodes[action_node->action];
							matching_generic_node->train_predict_step(NULL,
																	  state,
																	  post_train_node_histories);
						}
						break;
					case NODE_TYPE_SCOPE:
						{
							ScopeNode* scope_node = (ScopeNode*)node;
							ScopeNode* matching_generic_node;
							for (int c_index = 0; c_index < (int)scope->child_scopes.size(); c_index++) {
								if (scope_node->scope == scope->child_scopes[c_index]) {
									matching_generic_node = scope->generic_scope_nodes[c_index];
									break;
								}
							}
							matching_generic_node->train_predict_step(NULL,
																	  state,
																	  post_train_node_histories);
						}
						break;
					}
				}
				for (int h_index = explore_index+1+random_index; h_index < (int)scope_history->node_histories.size(); h_index++) {
					AbstractNode* node = scope_history->node_histories[h_index]->node;
					node->train_predict_step(scope_history->node_histories[h_index],
											 state,
											 post_train_node_histories);
				}
			} else {
				for (int h_index = explore_index+1; h_index < (int)scope_history->node_histories.size(); h_index++) {
					AbstractNode* node = scope_history->node_histories[h_index]->node;
					node->train_predict_step(scope_history->node_histories[h_index],
											 state,
											 post_train_node_histories);
				}
			}

			scope->score_network->activate(state);

			Eigen::VectorXf state_error;
			state_error.resize(NUM_STATES);
			state_error.setConstant(0.0);

			double improvement = scope->batch_target_vals[sample_index] - scope_history->start_score;
			scope->score_network->backprop(improvement,
										   state_error);

			for (int h_index = (int)post_train_node_histories.size()-1; h_index >= 0; h_index--) {
				post_train_node_histories[h_index]->backprop(state_error);
			}
			for (int h_index = (int)pre_train_node_histories.size()-1; h_index >= 0; h_index--) {
				pre_train_node_histories[h_index]->backprop(state_error);
			}

			scope->start_score_network->backprop(scope->batch_target_vals[sample_index],
												 state_error);

			scope->obs_network->backprop(state_error);

			if (scope_history->outer_node != NULL) {
				scope_history->outer_node->in_network->backprop(state_error);
			}

			if (scope->score_network->last_update_iter != wrapper->train_iter_index) {
				scope->score_network->update();

				scope->score_network->last_update_iter = wrapper->train_iter_index;
			}

			for (int h_index = (int)post_train_node_histories.size()-1; h_index >= 0; h_index--) {
				post_train_node_histories[h_index]->update(wrapper->train_iter_index);
			}
			for (int h_index = (int)pre_train_node_histories.size()-1; h_index >= 0; h_index--) {
				pre_train_node_histories[h_index]->update(wrapper->train_iter_index);
			}

			scope->start_score_network->update();

			scope->obs_network->update();

			if (scope_history->outer_node != NULL) {
				scope_history->outer_node->in_network->update();
			}

			wrapper->train_iter_index++;

			for (int h_index = 0; h_index < (int)pre_train_node_histories.size(); h_index++) {
				delete pre_train_node_histories[h_index];
			}
			for (int h_index = 0; h_index < (int)post_train_node_histories.size(); h_index++) {
				delete post_train_node_histories[h_index];
			}
		}

		/**
		 * - signal
		 */
		{
			Eigen::VectorXf state;
			state.resize(NUM_STATES);
			state.setConstant(0.0);

			if (scope_history->outer_node != NULL) {
				scope_history->outer_node->in_network->activate(
					scope_history->outer_state,
					state);
			}

			scope->obs_network->activate(state,
										 scope_history->obs);

			scope->start_score_network->activate(state);

			vector<TrainAbstractNodeHistory*> train_node_histories;
			for (int h_index = 0; h_index < (int)scope_history->node_histories.size(); h_index++) {
				AbstractNode* node = scope_history->node_histories[h_index]->node;
				node->train_step(scope_history->node_histories[h_index],
								 state,
								 train_node_histories);
			}

			scope->score_network->activate(state);

			Eigen::VectorXf state_error;
			state_error.resize(NUM_STATES);
			state_error.setConstant(0.0);

			double improvement = scope->batch_target_vals[sample_index] - scope_history->start_score;
			scope->score_network->backprop(improvement,
										   state_error);

			for (int h_index = (int)train_node_histories.size()-1; h_index >= 0; h_index--) {
				train_node_histories[h_index]->backprop(state_error);
			}

			scope->start_score_network->backprop(scope->batch_target_vals[sample_index],
												 state_error);

			scope->obs_network->backprop(state_error);

			if (scope_history->outer_node != NULL) {
				scope_history->outer_node->in_network->backprop(state_error);
			}

			if (scope->score_network->last_update_iter != wrapper->train_iter_index) {
				scope->score_network->update();

				scope->score_network->last_update_iter = wrapper->train_iter_index;
			}

			for (int h_index = (int)train_node_histories.size()-1; h_index >= 0; h_index--) {
				train_node_histories[h_index]->update(wrapper->train_iter_index);
			}

			scope->start_score_network->update();

			scope->obs_network->update();

			if (scope_history->outer_node != NULL) {
				scope_history->outer_node->in_network->update();
			}

			wrapper->train_iter_index++;

			for (int h_index = 0; h_index < (int)train_node_histories.size(); h_index++) {
				delete train_node_histories[h_index];
			}
		}
	}
}

void train_predict_helper(SolutionWrapper* wrapper,
						  double target_val) {
	for (int i_index = 0; i_index < (int)wrapper->run_predict_scope_histories.size(); i_index++) {
		ScopeHistory* scope_history = wrapper->run_predict_scope_histories[i_index];
		Scope* scope = scope_history->scope;

		if (scope->batch_scope_histories.size() < PREDICT_BATCH_SIZE) {
			scope->batch_scope_histories.push_back(scope_history->copy());
			scope->batch_indexes.push_back(wrapper->run_predict_indexes[i_index]);
			scope->batch_is_existing.push_back(wrapper->run_predict_is_existing[i_index]);
			scope->batch_target_vals.push_back(target_val);
		} else {
			delete scope->batch_scope_histories[scope->batch_index];
			scope->batch_scope_histories[scope->batch_index] = scope_history->copy();
			scope->batch_indexes[scope->batch_index] = wrapper->run_predict_indexes[i_index];
			scope->batch_is_existing[scope->batch_index] = wrapper->run_predict_is_existing[i_index];
			scope->batch_target_vals[scope->batch_index] = target_val;
		}
		scope->batch_index++;
		if (scope->batch_index >= PREDICT_BATCH_SIZE) {
			scope->batch_index = 0;
		}

		if (scope->batch_scope_histories.size() >= PREDICT_MIN_BATCH_SIZE) {
			train_predict_helper(scope,
								 wrapper);
		}
	}

	wrapper->run_predict_scope_histories.clear();
	wrapper->run_predict_indexes.clear();
	wrapper->run_predict_is_existing.clear();
}
