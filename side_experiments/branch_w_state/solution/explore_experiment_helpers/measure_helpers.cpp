#include "explore_experiment.h"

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
#include "utilities.h"

using namespace std;

void ExploreExperiment::measure_check_activate(vector<double>& obs,
											   ExploreExperimentHistory* history,
											   SolutionWrapper* wrapper) {
	if (wrapper->is_explore
			&& wrapper->experiment_index == this->experiment_index) {
		this->existing_score_network->activate(wrapper->states.back(),
											   obs);
		double existing_predicted = this->existing_score_network->output->acti_vals[0];
		this->new_score_network->activate(wrapper->states.back(),
										  obs);
		double new_predicted = this->new_score_network->output->acti_vals[0];

		bool is_branch;
		if (new_predicted >= existing_predicted) {
			is_branch = true;
		} else {
			is_branch = false;
		}

		#if defined(MDEBUG) && MDEBUG
		if (wrapper->curr_run_seed%2 == 0) {
			is_branch = true;
		} else {
			is_branch = false;
		}
		wrapper->curr_run_seed = xorshift(wrapper->curr_run_seed);
		#endif /* MDEBUG */

		if (is_branch) {
			wrapper->run_predict_scope_histories.push_back(wrapper->scope_histories.back());
			wrapper->run_predict_indexes.push_back(wrapper->scope_histories.back()->node_histories.size()-1);
			wrapper->run_predict_is_existing.push_back(false);
			if (this->scope_context->predict_explore_num_stabilize < NEW_SCOPE_NUM_STABILIZE) {
				this->scope_context->predict_explore_num_stabilize++;
			}

			ExploreExperimentState* new_experiment_state = new ExploreExperimentState(this);
			new_experiment_state->step_index = 0;
			wrapper->experiment_context.back() = new_experiment_state;
		} else {
			wrapper->run_predict_scope_histories.push_back(wrapper->scope_histories.back());
			wrapper->run_predict_indexes.push_back(wrapper->scope_histories.back()->node_histories.size()-1);
			wrapper->run_predict_is_existing.push_back(true);
		}
	}
}

void ExploreExperiment::measure_step(vector<double>& obs,
									 int& action,
									 bool& is_next,
									 SolutionWrapper* wrapper) {
	ExploreExperimentState* experiment_state = (ExploreExperimentState*)wrapper->experiment_context.back();

	if (experiment_state->step_index >= (int)this->best_step_types.size()) {
		wrapper->node_context.back() = this->exit_next_node;

		delete experiment_state;
		wrapper->experiment_context.back() = NULL;
	} else {
		if (this->best_step_types[experiment_state->step_index] == STEP_TYPE_ACTION) {
			action = this->best_indexes[experiment_state->step_index];
			is_next = true;

			wrapper->num_actions++;
		} else {
			ScopeNode* generic_scope_node = this->scope_context->generic_scope_nodes[
				this->best_indexes[experiment_state->step_index]];
			generic_scope_node->experiment_step(obs,
												action,
												is_next,
												wrapper);
		}
	}
}

void ExploreExperiment::measure_callback(vector<double>& obs,
										 SolutionWrapper* wrapper) {
	ExploreExperimentState* experiment_state = (ExploreExperimentState*)wrapper->experiment_context.back();

	int action = this->best_indexes[experiment_state->step_index];
	ActionNode* generic_action_node = this->scope_context->generic_action_nodes[action];
	generic_action_node->experiment_step_callback(obs,
												  wrapper);

	experiment_state->step_index++;
}

void ExploreExperiment::measure_exit_step(vector<double>& obs,
										  SolutionWrapper* wrapper) {
	ExploreExperimentState* experiment_state = (ExploreExperimentState*)wrapper->experiment_context[wrapper->experiment_context.size() - 2];

	ScopeNode* generic_scope_node = this->scope_context->generic_scope_nodes[
		this->best_indexes[experiment_state->step_index]];
	generic_scope_node->experiment_exit_step(obs,
											 wrapper);

	experiment_state->step_index++;
}

void ExploreExperiment::measure_backprop(double target_val,
										 ExploreExperimentHistory* history,
										 SolutionWrapper* wrapper) {
	if (wrapper->is_explore
			&& wrapper->experiment_index == this->experiment_index) {
		this->sum_vals += target_val;

		this->state_iter++;
		if (this->state_iter >= MEASURE_NUM_DATAPOINTS) {
			double existing_val_average;
			switch (this->node_context->type) {
			case NODE_TYPE_NOOP:
				{
					NoopNode* noop_node = (NoopNode*)this->node_context;
					existing_val_average = noop_node->val_average;
				}
				break;
			case NODE_TYPE_ACTION:
				{
					ActionNode* action_node = (ActionNode*)this->node_context;
					existing_val_average = action_node->val_average;
				}
				break;
			case NODE_TYPE_SCOPE:
				{
					ScopeNode* scope_node = (ScopeNode*)this->node_context;
					existing_val_average = scope_node->val_average;
				}
				break;
			case NODE_TYPE_BRANCH:
				{
					BranchNode* branch_node = (BranchNode*)this->node_context;
					if (this->is_branch) {
						existing_val_average = branch_node->branch_val_average;
					} else {
						existing_val_average = branch_node->original_val_average;
					}
				}
				break;
			}
			double new_val_average = this->sum_vals / MEASURE_NUM_DATAPOINTS;

			double local_improvement = new_val_average - existing_val_average;

			double average_instances_per_run;
			switch (this->node_context->type) {
			case NODE_TYPE_NOOP:
				{
					NoopNode* noop_node = (NoopNode*)this->node_context;
					average_instances_per_run = noop_node->average_instances_per_run;
				}
				break;
			case NODE_TYPE_ACTION:
				{
					ActionNode* action_node = (ActionNode*)this->node_context;
					average_instances_per_run = action_node->average_instances_per_run;
				}
				break;
			case NODE_TYPE_SCOPE:
				{
					ScopeNode* scope_node = (ScopeNode*)this->node_context;
					average_instances_per_run = scope_node->average_instances_per_run;
				}
				break;
			default:
			// case NODE_TYPE_BRANCH:
				{
					BranchNode* branch_node = (BranchNode*)this->node_context;
					if (this->is_branch) {
						average_instances_per_run = branch_node->branch_average_instances_per_run;
					} else {
						average_instances_per_run = branch_node->original_average_instances_per_run;
					}
				}
				break;
			}
			double global_improvement = average_instances_per_run * local_improvement;

			bool is_success = false;
			if (local_improvement > 0.0) {
				if ((int)this->scope_context->measure_last_scores.size() >= MEASURE_MIN_NUM_LAST_TRACK) {
					int num_better_than = 0;
					for (list<double>::iterator it = this->scope_context->measure_last_scores.begin();
							it != this->scope_context->measure_last_scores.end(); it++) {
						if (global_improvement >= *it) {
							num_better_than++;
						}
					}

					double target_better_than = MEASURE_LAST_BETTER_THAN_RATIO * (double)this->scope_context->measure_last_scores.size();

					if (num_better_than >= target_better_than) {
						is_success = true;
					}

					if ((int)this->scope_context->measure_last_scores.size() >= MEASURE_NUM_LAST_TRACK) {
						this->scope_context->measure_last_scores.pop_front();
					}
					this->scope_context->measure_last_scores.push_back(global_improvement);
				} else {
					this->scope_context->measure_last_scores.push_back(global_improvement);
				}
			}

			#if defined(MDEBUG) && MDEBUG
			if (is_success || rand()%2 == 0) {
			#else
			if (is_success) {
			#endif /* MDEBUG */
				add(wrapper);

				int experiment_index = this->experiment_index;

				delete this;

				for (int s_index = 0; s_index < (int)wrapper->solution->scopes.size(); s_index++) {
					clean_scope(wrapper->solution->scopes[s_index],
								wrapper);
				}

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
			} else {
				this->try_iter++;
				if (this->try_iter >= EXPERIMENT_MAX_TRIES) {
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
				} else {
					this->new_state_histories.clear();
					this->new_obs_histories.clear();
					this->new_target_val_histories.clear();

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
		}
	}
}
