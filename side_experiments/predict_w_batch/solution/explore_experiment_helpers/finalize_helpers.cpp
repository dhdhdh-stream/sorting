#include "explore_experiment.h"

#include <ctime>
#include <iostream>
#include <sstream>

#include "action_node.h"
#include "branch_node.h"
#include "constants.h"
#include "globals.h"
#include "network.h"
#include "noop_node.h"
#include "obs_network.h"
#include "predict_network.h"
#include "scope.h"
#include "scope_node.h"
#include "score_network.h"
#include "solution.h"
#include "solution_helpers.h"
#include "solution_wrapper.h"
#include "transition_network.h"
#include "utilities.h"

using namespace std;

void ExploreExperiment::add(SolutionWrapper* wrapper) {
	if (wrapper->solution->curr_score > wrapper->best_solution->curr_score) {
		delete wrapper->best_solution;
		wrapper->best_solution = new Solution(wrapper->solution);
	}

	stringstream ss;
	ss << get_time() << "; ";
	ss << "timestamp: " << wrapper->solution->timestamp << "; ";
	ss << "iters_since_update: " << wrapper->iters_since_update << "; ";
	ss << "sum_iters: " << wrapper->solution->sum_iters << "; ";
	ss << "num_predict_hits: " << wrapper->num_predict_hits << "; ";
	ss << "num_predict_misses: " << wrapper->num_predict_misses << "; ";
	ss << "predict_score: " << wrapper->solution->predict_score << "; ";
	ss << "non_predict_score: " << wrapper->solution->non_predict_score << "; ";
	ss << "run_average_num_actions: " << wrapper->solution->run_average_num_actions << "; ";
	ss << "predict_rate: " << wrapper->solution->predict_rate << "; ";
	ss << "Experiment" << "; ";
	ss << "this->scope_context->id: " << this->scope_context->id << "; ";
	ss << "this->node_context->id: " << this->node_context->id << "; ";
	ss << "this->is_branch: " << this->is_branch << "; ";
	ss << "new explore path:";
	for (int s_index = 0; s_index < (int)this->best_step_types.size(); s_index++) {
		if (this->best_step_types[s_index] == STEP_TYPE_ACTION) {
			ss << " " << this->best_indexes[s_index];
		} else {
			ss << " E" << this->scope_context->child_scopes[this->best_indexes[s_index]]->id;
		}
	}
	ss << "; ";
	ss << "is_signal: " << this->is_signal << "; ";

	if (this->exit_next_node == NULL) {
		ss << "this->exit_next_node->id: " << -1 << "; ";
	} else {
		ss << "this->exit_next_node->id: " << this->exit_next_node->id << "; ";
	}

	wrapper->solution->improvement_history.push_back(wrapper->solution->curr_score);
	cout << "previous_val_average: " << wrapper->solution->curr_score << endl;

	wrapper->solution->change_history.push_back(ss.str());

	cout << ss.str() << endl;

	stringstream log_ss;
	for (int i_index = 0; i_index < (int)wrapper->logs.size(); i_index++) {
		log_ss << wrapper->logs[i_index] << "; ";
	}
	wrapper->logs.clear();
	wrapper->solution->log_history.push_back(log_ss.str());

	double average_instances_per_hit;
	double average_instances_per_run;
	double val_average;
	switch (this->node_context->type) {
	case NODE_TYPE_NOOP:
		{
			NoopNode* noop_node = (NoopNode*)this->node_context;
			average_instances_per_hit = noop_node->average_instances_per_hit;
			average_instances_per_run = noop_node->average_instances_per_run;
			val_average = noop_node->val_average;
		}
		break;
	case NODE_TYPE_ACTION:
		{
			ActionNode* action_node = (ActionNode*)this->node_context;
			average_instances_per_hit = action_node->average_instances_per_hit;
			average_instances_per_run = action_node->average_instances_per_run;
			val_average = action_node->val_average;
		}
		break;
	case NODE_TYPE_SCOPE:
		{
			ScopeNode* scope_node = (ScopeNode*)this->node_context;
			average_instances_per_hit = scope_node->average_instances_per_hit;
			average_instances_per_run = scope_node->average_instances_per_run;
			val_average = scope_node->val_average;
		}
		break;
	case NODE_TYPE_BRANCH:
		{
			BranchNode* branch_node = (BranchNode*)this->node_context;
			if (this->is_branch) {
				average_instances_per_hit = branch_node->branch_average_instances_per_hit;
				average_instances_per_run = branch_node->branch_average_instances_per_run;
				val_average = branch_node->branch_val_average;
			} else {
				average_instances_per_hit = branch_node->original_average_instances_per_hit;
				average_instances_per_run = branch_node->original_average_instances_per_run;
				val_average = branch_node->original_val_average;
			}
		}
		break;
	}

	vector<AbstractNode*> new_nodes;
	for (int s_index = 0; s_index < (int)this->best_step_types.size(); s_index++) {
		if (this->best_step_types[s_index] == STEP_TYPE_ACTION) {
			ActionNode* new_action_node = new ActionNode();
			new_action_node->parent = scope_context;
			new_action_node->id = scope_context->node_counter;
			scope_context->node_counter++;
			scope_context->nodes[new_action_node->id] = new_action_node;

			new_action_node->is_generic = false;
			new_action_node->action = this->best_indexes[s_index];

			ActionNode* generic_action_node = this->scope_context->generic_action_nodes[this->best_indexes[s_index]];
			new_action_node->obs_network = new ObsNetwork(generic_action_node->obs_network);
			new_action_node->predict_network = new PredictNetwork(generic_action_node->predict_network);

			new_action_node->average_instances_per_hit = average_instances_per_hit;
			new_action_node->average_instances_per_run = average_instances_per_run;
			new_action_node->val_average = val_average;

			new_action_node->predict_rate = 0.5;

			new_nodes.push_back(new_action_node);
		} else {
			ScopeNode* new_scope_node = new ScopeNode();
			new_scope_node->parent = scope_context;
			new_scope_node->id = scope_context->node_counter;
			scope_context->node_counter++;
			scope_context->nodes[new_scope_node->id] = new_scope_node;

			new_scope_node->is_generic = false;

			ScopeNode* generic_scope_node = this->scope_context->generic_scope_nodes[this->best_indexes[s_index]];

			new_scope_node->in_network = new TransitionNetwork(generic_scope_node->in_network);

			new_scope_node->scope = this->scope_context->child_scopes[this->best_indexes[s_index]];

			new_scope_node->out_network = new TransitionNetwork(generic_scope_node->out_network);

			new_scope_node->predict_network = new PredictNetwork(generic_scope_node->predict_network);

			new_scope_node->average_instances_per_hit = average_instances_per_hit;
			new_scope_node->average_instances_per_run = average_instances_per_run;
			new_scope_node->val_average = val_average;

			new_scope_node->predict_rate = 0.5;

			new_nodes.push_back(new_scope_node);
		}
	}

	NoopNode* new_ending_node = NULL;

	int exit_node_id;
	AbstractNode* exit_node;
	if (this->exit_next_node == NULL) {
		new_ending_node = new NoopNode();
		new_ending_node->parent = this->scope_context;
		new_ending_node->id = this->scope_context->node_counter;
		this->scope_context->node_counter++;

		double average_instances_per_hit;
		double average_instances_per_run;
		double val_average;
		for (map<int, AbstractNode*>::iterator it = this->scope_context->nodes.begin();
				it != this->scope_context->nodes.end(); it++) {
			if (it->second->type == NODE_TYPE_NOOP) {
				NoopNode* noop_node = (NoopNode*)it->second;
				if (noop_node->next_node == NULL) {
					noop_node->next_node_id = new_ending_node->id;
					noop_node->next_node = new_ending_node;

					new_ending_node->ancestor_ids.push_back(noop_node->id);

					average_instances_per_hit = noop_node->average_instances_per_hit;
					average_instances_per_run = noop_node->average_instances_per_run;
					val_average = noop_node->val_average;

					break;
				}
			}
		}

		this->scope_context->nodes[new_ending_node->id] = new_ending_node;

		new_ending_node->next_node_id = -1;
		new_ending_node->next_node = NULL;

		new_ending_node->average_instances_per_hit = average_instances_per_hit;
		new_ending_node->average_instances_per_run = average_instances_per_run;
		new_ending_node->val_average = val_average;

		new_ending_node->predict_rate = 0.5;

		exit_node_id = new_ending_node->id;
		exit_node = new_ending_node;
	} else {
		exit_node_id = this->exit_next_node->id;
		exit_node = this->exit_next_node;
	}

	BranchNode* new_branch_node = new BranchNode();
	new_branch_node->parent = scope_context;
	new_branch_node->id = scope_context->node_counter;
	scope_context->node_counter++;
	scope_context->nodes[new_branch_node->id] = new_branch_node;

	switch (this->node_context->type) {
	case NODE_TYPE_NOOP:
		{
			NoopNode* noop_node = (NoopNode*)this->node_context;

			if (noop_node->next_node == NULL) {
				if (new_ending_node != NULL) {
					new_ending_node->ancestor_ids.push_back(new_branch_node->id);

					new_branch_node->original_next_node_id = new_ending_node->id;
					new_branch_node->original_next_node = new_ending_node;
				} else {
					new_ending_node = new NoopNode();
					new_ending_node->parent = this->scope_context;
					new_ending_node->id = this->scope_context->node_counter;
					this->scope_context->node_counter++;

					double average_instances_per_hit;
					double average_instances_per_run;
					double val_average;
					for (map<int, AbstractNode*>::iterator it = this->scope_context->nodes.begin();
							it != this->scope_context->nodes.end(); it++) {
						if (it->second->type == NODE_TYPE_NOOP) {
							NoopNode* p_noop_node = (NoopNode*)it->second;
							if (p_noop_node->next_node == NULL) {
								p_noop_node->next_node_id = new_ending_node->id;
								p_noop_node->next_node = new_ending_node;

								new_ending_node->ancestor_ids.push_back(p_noop_node->id);

								average_instances_per_hit = p_noop_node->average_instances_per_hit;
								average_instances_per_run = p_noop_node->average_instances_per_run;
								val_average = p_noop_node->val_average;

								break;
							}
						}
					}

					this->scope_context->nodes[new_ending_node->id] = new_ending_node;

					new_ending_node->next_node_id = -1;
					new_ending_node->next_node = NULL;

					new_ending_node->average_instances_per_hit = average_instances_per_hit;
					new_ending_node->average_instances_per_run = average_instances_per_run;
					new_ending_node->val_average = val_average;

					new_ending_node->predict_rate = 0.5;

					new_ending_node->ancestor_ids.push_back(new_branch_node->id);

					new_branch_node->original_next_node_id = new_ending_node->id;
					new_branch_node->original_next_node = new_ending_node;
				}
			} else {
				for (int a_index = 0; a_index < (int)noop_node->next_node->ancestor_ids.size(); a_index++) {
					if (noop_node->next_node->ancestor_ids[a_index] == noop_node->id) {
						noop_node->next_node->ancestor_ids.erase(
							noop_node->next_node->ancestor_ids.begin() + a_index);
						break;
					}
				}
				noop_node->next_node->ancestor_ids.push_back(new_branch_node->id);

				new_branch_node->original_next_node_id = noop_node->next_node_id;
				new_branch_node->original_next_node = noop_node->next_node;
			}
		}
		break;
	case NODE_TYPE_ACTION:
		{
			ActionNode* action_node = (ActionNode*)this->node_context;

			for (int a_index = 0; a_index < (int)action_node->next_node->ancestor_ids.size(); a_index++) {
				if (action_node->next_node->ancestor_ids[a_index] == action_node->id) {
					action_node->next_node->ancestor_ids.erase(
						action_node->next_node->ancestor_ids.begin() + a_index);
					break;
				}
			}
			action_node->next_node->ancestor_ids.push_back(new_branch_node->id);

			new_branch_node->original_next_node_id = action_node->next_node_id;
			new_branch_node->original_next_node = action_node->next_node;
		}
		break;
	case NODE_TYPE_SCOPE:
		{
			ScopeNode* scope_node = (ScopeNode*)this->node_context;

			for (int a_index = 0; a_index < (int)scope_node->next_node->ancestor_ids.size(); a_index++) {
				if (scope_node->next_node->ancestor_ids[a_index] == scope_node->id) {
					scope_node->next_node->ancestor_ids.erase(
						scope_node->next_node->ancestor_ids.begin() + a_index);
					break;
				}
			}
			scope_node->next_node->ancestor_ids.push_back(new_branch_node->id);

			new_branch_node->original_next_node_id = scope_node->next_node_id;
			new_branch_node->original_next_node = scope_node->next_node;
		}
		break;
	case NODE_TYPE_BRANCH:
		{
			BranchNode* branch_node = (BranchNode*)this->node_context;

			if (this->is_branch) {
				for (int a_index = 0; a_index < (int)branch_node->branch_next_node->ancestor_ids.size(); a_index++) {
					if (branch_node->branch_next_node->ancestor_ids[a_index] == branch_node->id) {
						branch_node->branch_next_node->ancestor_ids.erase(
							branch_node->branch_next_node->ancestor_ids.begin() + a_index);
						break;
					}
				}
				branch_node->branch_next_node->ancestor_ids.push_back(new_branch_node->id);

				new_branch_node->original_next_node_id = branch_node->branch_next_node_id;
				new_branch_node->original_next_node = branch_node->branch_next_node;
			} else {
				for (int a_index = 0; a_index < (int)branch_node->original_next_node->ancestor_ids.size(); a_index++) {
					if (branch_node->original_next_node->ancestor_ids[a_index] == branch_node->id) {
						branch_node->original_next_node->ancestor_ids.erase(
							branch_node->original_next_node->ancestor_ids.begin() + a_index);
						break;
					}
				}
				branch_node->original_next_node->ancestor_ids.push_back(new_branch_node->id);

				new_branch_node->original_next_node_id = branch_node->original_next_node_id;
				new_branch_node->original_next_node = branch_node->original_next_node;
			}
		}
		break;
	}

	if (this->best_step_types.size() == 0) {
		exit_node->ancestor_ids.push_back(new_branch_node->id);

		new_branch_node->branch_next_node_id = exit_node_id;
		new_branch_node->branch_next_node = exit_node;
	} else {
		new_nodes[0]->ancestor_ids.push_back(new_branch_node->id);

		new_branch_node->branch_next_node_id = new_nodes[0]->id;
		new_branch_node->branch_next_node = new_nodes[0];
	}

	switch (this->node_context->type) {
	case NODE_TYPE_NOOP:
		{
			NoopNode* noop_node = (NoopNode*)this->node_context;

			noop_node->next_node_id = new_branch_node->id;
			noop_node->next_node = new_branch_node;
		}
		break;
	case NODE_TYPE_ACTION:
		{
			ActionNode* action_node = (ActionNode*)this->node_context;

			action_node->next_node_id = new_branch_node->id;
			action_node->next_node = new_branch_node;
		}
		break;
	case NODE_TYPE_SCOPE:
		{
			ScopeNode* scope_node = (ScopeNode*)this->node_context;

			scope_node->next_node_id = new_branch_node->id;
			scope_node->next_node = new_branch_node;
		}
		break;
	case NODE_TYPE_BRANCH:
		{
			BranchNode* branch_node = (BranchNode*)this->node_context;

			if (this->is_branch) {
				branch_node->branch_next_node_id = new_branch_node->id;
				branch_node->branch_next_node = new_branch_node;
			} else {
				branch_node->original_next_node_id = new_branch_node->id;
				branch_node->original_next_node = new_branch_node;
			}
		}
		break;
	}
	new_branch_node->ancestor_ids.push_back(this->node_context->id);

	new_branch_node->original_score_network = this->existing_score_network;
	this->existing_score_network = NULL;
	new_branch_node->branch_score_network = this->new_score_network;
	this->new_score_network = NULL;

	new_branch_node->ramp = STARTING_RAMP;
	new_branch_node->existing_sum_score = 0.0;
	new_branch_node->existing_count = 0;
	new_branch_node->new_sum_score = 0.0;
	new_branch_node->new_count = 0;

	new_branch_node->was_signal = this->is_signal;

	new_branch_node->consec_original = 0;
	new_branch_node->consec_branch = 0;

	new_branch_node->original_average_instances_per_hit = average_instances_per_hit;
	new_branch_node->original_average_instances_per_run = average_instances_per_run;
	new_branch_node->original_val_average = val_average;
	new_branch_node->branch_average_instances_per_hit = average_instances_per_hit;
	new_branch_node->branch_average_instances_per_run = average_instances_per_run;
	new_branch_node->branch_val_average = val_average;

	new_branch_node->branch_predict_network = new ScoreNetwork(NUM_STATES);

	new_branch_node->predict_rate = 0.5;

	for (int n_index = 0; n_index < (int)new_nodes.size(); n_index++) {
		int next_node_id;
		AbstractNode* next_node;
		if (n_index == (int)new_nodes.size()-1) {
			next_node_id = exit_node_id;
			next_node = exit_node;
		} else {
			next_node_id = new_nodes[n_index+1]->id;
			next_node = new_nodes[n_index+1];
		}

		switch (new_nodes[n_index]->type) {
		case NODE_TYPE_ACTION:
			{
				ActionNode* action_node = (ActionNode*)new_nodes[n_index];
				action_node->next_node_id = next_node_id;
				action_node->next_node = next_node;
			}
			break;
		case NODE_TYPE_SCOPE:
			{
				ScopeNode* scope_node = (ScopeNode*)new_nodes[n_index];
				scope_node->next_node_id = next_node_id;
				scope_node->next_node = next_node;
			}
			break;
		}

		next_node->ancestor_ids.push_back(new_nodes[n_index]->id);
	}

	if (this->scope_context == wrapper->solution->starting_scope) {
		wrapper->solution->starting_scope_num_improvements++;
		if (wrapper->solution->starting_scope_num_improvements >= GENERALIZE_ITER) {
			Scope* new_scope = new Scope();
			new_scope->id = wrapper->solution->scopes.size();
			new_scope->node_counter = 0;
			wrapper->solution->scopes.push_back(new_scope);

			wrapper->ramp_tracker.push_back(map<BranchNode*, bool>());

			NoopNode* start_node = new NoopNode();
			start_node->parent = new_scope;
			start_node->id = new_scope->node_counter;
			new_scope->node_counter++;
			new_scope->nodes[start_node->id] = start_node;

			start_node->average_instances_per_run = 1.0;
			start_node->average_instances_per_hit = 1.0;
			start_node->val_average = wrapper->solution->curr_score;

			start_node->predict_rate = 0.5;

			ScopeNode* scope_node = new ScopeNode();
			scope_node->parent = new_scope;
			scope_node->id = new_scope->node_counter;
			new_scope->node_counter++;
			new_scope->nodes[scope_node->id] = scope_node;

			scope_node->is_generic = false;

			scope_node->in_network = new TransitionNetwork(NUM_STATES,
														   NUM_STATES);

			scope_node->scope = wrapper->solution->starting_scope;

			scope_node->out_network = new TransitionNetwork(NUM_STATES,
															NUM_STATES);

			scope_node->predict_network = new PredictNetwork(NUM_STATES);

			scope_node->average_instances_per_run = 1.0;
			scope_node->average_instances_per_hit = 1.0;
			scope_node->val_average = wrapper->solution->curr_score;

			scope_node->predict_rate = 0.5;

			NoopNode* end_node = new NoopNode();
			end_node->parent = new_scope;
			end_node->id = new_scope->node_counter;
			new_scope->node_counter++;
			new_scope->nodes[end_node->id] = end_node;

			end_node->average_instances_per_run = 1.0;
			end_node->average_instances_per_hit = 1.0;
			end_node->val_average = wrapper->solution->curr_score;

			end_node->predict_rate = 0.5;

			start_node->next_node_id = scope_node->id;
			start_node->next_node = scope_node;

			scope_node->ancestor_ids.push_back(start_node->id);

			scope_node->next_node_id = end_node->id;
			scope_node->next_node = end_node;

			end_node->ancestor_ids.push_back(scope_node->id);

			end_node->next_node_id = -1;
			end_node->next_node = NULL;

			new_scope->obs_network = new ObsNetwork(
				wrapper->solution->starting_scope->obs_network);
			new_scope->start_score_network = new ScoreNetwork(
				wrapper->solution->starting_scope->start_score_network);

			new_scope->predict_explore_num_stabilize = 0;
			new_scope->predict_existing_num_stabilize = 0;

			new_scope->predict_rate = 0.5;

			new_scope->score_network = new ScoreNetwork(
				wrapper->solution->starting_scope->score_network);

			for (int a_index = 0; a_index < wrapper->solution->num_actions; a_index++) {
				ActionNode* new_action_node = new ActionNode();
				new_action_node->parent = new_scope;
				new_action_node->id = new_scope->node_counter;
				new_scope->node_counter++;
				new_scope->nodes[new_action_node->id] = new_action_node;

				new_action_node->is_generic = true;
				new_action_node->action = a_index;

				new_action_node->obs_network = new ObsNetwork(
					wrapper->solution->starting_scope->generic_action_nodes[a_index]->obs_network);

				new_action_node->predict_network = new PredictNetwork(
					wrapper->solution->starting_scope->generic_action_nodes[a_index]->predict_network);

				new_action_node->average_instances_per_run = 1.0;
				new_action_node->average_instances_per_hit = 1.0;
				new_action_node->val_average = wrapper->solution->curr_score;

				new_action_node->predict_rate = 0.5;

				new_action_node->next_node_id = -1;
				new_action_node->next_node = NULL;

				new_scope->generic_action_nodes.push_back(new_action_node);
			}

			new_scope->child_scopes = wrapper->solution->starting_scope->child_scopes;
			for (int c_index = 0; c_index < (int)new_scope->child_scopes.size(); c_index++) {
				ScopeNode* new_scope_node = new ScopeNode();
				new_scope_node->parent = new_scope;
				new_scope_node->id = new_scope->node_counter;
				new_scope->node_counter++;
				new_scope->nodes[new_scope_node->id] = new_scope_node;

				new_scope_node->is_generic = true;

				new_scope_node->in_network = new TransitionNetwork(
					wrapper->solution->starting_scope->generic_scope_nodes[c_index]->in_network);

				new_scope_node->scope = new_scope->child_scopes[c_index];

				new_scope_node->out_network = new TransitionNetwork(
					wrapper->solution->starting_scope->generic_scope_nodes[c_index]->out_network);

				new_scope_node->predict_network = new PredictNetwork(
					wrapper->solution->starting_scope->generic_scope_nodes[c_index]->predict_network);

				new_scope_node->average_instances_per_run = 1.0;
				new_scope_node->average_instances_per_hit = 1.0;
				new_scope_node->val_average = wrapper->solution->curr_score;

				new_scope_node->predict_rate = 0.5;

				new_scope_node->next_node_id = -1;
				new_scope_node->next_node = NULL;

				new_scope->generic_scope_nodes.push_back(new_scope_node);
			}

			new_scope->child_scopes.push_back(wrapper->solution->starting_scope);
			{
				ScopeNode* new_scope_node = new ScopeNode();
				new_scope_node->parent = new_scope;
				new_scope_node->id = new_scope->node_counter;
				new_scope->node_counter++;
				new_scope->nodes[new_scope_node->id] = new_scope_node;

				new_scope_node->is_generic = true;

				new_scope_node->in_network = new TransitionNetwork(NUM_STATES,
																   NUM_STATES);

				new_scope_node->scope = new_scope->child_scopes.back();

				new_scope_node->out_network = new TransitionNetwork(NUM_STATES,
																	NUM_STATES);

				new_scope_node->predict_network = new PredictNetwork(NUM_STATES);

				new_scope_node->average_instances_per_run = 1.0;
				new_scope_node->average_instances_per_hit = 1.0;
				new_scope_node->val_average = wrapper->solution->curr_score;

				new_scope_node->predict_rate = 0.5;

				new_scope_node->next_node_id = -1;
				new_scope_node->next_node = NULL;

				new_scope->generic_scope_nodes.push_back(new_scope_node);
			}

			new_scope->train_new_last_scores = wrapper->solution->starting_scope->train_new_last_scores;

			wrapper->solution->starting_scope = new_scope;
			wrapper->solution->starting_scope_num_improvements = 0;
		}
	}

	for (int s_index = 0; s_index < (int)wrapper->solution->scopes.size(); s_index++) {
		Scope* scope = wrapper->solution->scopes[s_index];

		for (int h_index = 0; h_index < (int)scope->batch_scope_histories.size(); h_index++) {
			delete scope->batch_scope_histories[h_index];
		}
		scope->batch_scope_histories.clear();
		scope->batch_indexes.clear();
		scope->batch_is_existing.clear();
		scope->batch_target_vals.clear();
		scope->batch_index = 0;
	}

	wrapper->solution->timestamp++;
	wrapper->iters_since_update = 0;
	wrapper->num_predict_hits = 0;
	wrapper->num_predict_misses = 0;

	delete wrapper->previous_solution;
	wrapper->previous_solution = new Solution(wrapper->solution);
}
