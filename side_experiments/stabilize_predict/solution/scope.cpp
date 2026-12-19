#include "scope.h"

#include <algorithm>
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
#include "scope_node.h"
#include "score_network.h"
#include "solution.h"

using namespace std;

Scope::Scope() {
	this->predict_index = 0;
	this->predict_balance = 0;
}

Scope::~Scope() {
	for (map<int, AbstractNode*>::iterator it = this->nodes.begin();
			it != this->nodes.end(); it++) {
		delete it->second;
	}

	delete this->obs_network;
	delete this->start_score_network;

	delete this->score_network;

	/**
	 * - generic_action_nodes, generic_scope_nodes deleted in nodes
	 */

	for (int h_index = 0; h_index < (int)this->predict_scope_histories.size(); h_index++) {
		delete this->predict_scope_histories[h_index];
	}
}

void Scope::copy_from(Scope* original,
					  Solution* parent_solution) {
	this->node_counter = original->node_counter;

	for (map<int, AbstractNode*>::iterator it = original->nodes.begin();
			it != original->nodes.end(); it++) {
		switch (it->second->type) {
		case NODE_TYPE_NOOP:
			{
				NoopNode* original_noop_node = (NoopNode*)it->second;
				NoopNode* noop_node = new NoopNode();
				noop_node->parent = this;
				noop_node->id = it->first;
				noop_node->copy_from(original_noop_node,
									 parent_solution);
				this->nodes[noop_node->id] = noop_node;
			}
			break;
		case NODE_TYPE_ACTION:
			{
				ActionNode* original_action_node = (ActionNode*)it->second;
				ActionNode* action_node = new ActionNode();
				action_node->parent = this;
				action_node->id = it->first;
				action_node->copy_from(original_action_node);
				this->nodes[action_node->id] = action_node;
			}
			break;
		case NODE_TYPE_SCOPE:
			{
				ScopeNode* original_scope_node = (ScopeNode*)it->second;
				ScopeNode* scope_node = new ScopeNode();
				scope_node->parent = this;
				scope_node->id = it->first;
				scope_node->copy_from(original_scope_node,
									  parent_solution);
				this->nodes[scope_node->id] = scope_node;
			}
			break;
		case NODE_TYPE_BRANCH:
			{
				BranchNode* original_branch_node = (BranchNode*)it->second;
				BranchNode* branch_node = new BranchNode();
				branch_node->parent = this;
				branch_node->id = it->first;
				branch_node->copy_from(original_branch_node,
									   parent_solution);
				this->nodes[branch_node->id] = branch_node;
			}
			break;
		}
	}

	this->obs_network = new ObsNetwork(original->obs_network);
	this->start_score_network = new ScoreNetwork(original->start_score_network);

	this->predict_stabilized = original->predict_stabilized;

	this->predict_rate = original->predict_rate;

	this->score_network = new ScoreNetwork(original->score_network);

	for (int c_index = 0; c_index < (int)original->child_scopes.size(); c_index++) {
		this->child_scopes.push_back(parent_solution->scopes[original->child_scopes[c_index]->id]);
	}

	for (int a_index = 0; a_index < (int)original->generic_action_nodes.size(); a_index++) {
		ActionNode* action_node = (ActionNode*)this->nodes[original->generic_action_nodes[a_index]->id];
		this->generic_action_nodes.push_back(action_node);
	}

	for (int s_index = 0; s_index < (int)original->generic_scope_nodes.size(); s_index++) {
		ScopeNode* scope_node = (ScopeNode*)this->nodes[original->generic_scope_nodes[s_index]->id];
		this->generic_scope_nodes.push_back(scope_node);
	}

	this->train_new_last_scores = original->train_new_last_scores;
	this->predict_last_scores = original->predict_last_scores;
	this->measure_last_scores = original->measure_last_scores;

	this->predict_sum_samples = original->predict_sum_samples;

	this->predict_predict_average = original->predict_predict_average;
	this->predict_actual_average = original->predict_actual_average;
}

void Scope::save(ofstream& output_file) {
	output_file << this->node_counter << endl;

	output_file << this->nodes.size() << endl;
	for (map<int, AbstractNode*>::iterator it = this->nodes.begin();
			it != this->nodes.end(); it++) {
		output_file << it->first << endl;
		output_file << it->second->type << endl;
		it->second->save(output_file);
	}

	this->obs_network->save(output_file);
	this->start_score_network->save(output_file);

	output_file << this->predict_stabilized << endl;

	output_file << this->predict_rate << endl;

	this->score_network->save(output_file);

	output_file << this->child_scopes.size() << endl;
	for (int c_index = 0; c_index < (int)this->child_scopes.size(); c_index++) {
		output_file << this->child_scopes[c_index]->id << endl;
	}

	output_file << this->generic_action_nodes.size() << endl;
	for (int a_index = 0; a_index < (int)this->generic_action_nodes.size(); a_index++) {
		output_file << this->generic_action_nodes[a_index]->id << endl;
	}

	for (int s_index = 0; s_index < (int)this->generic_scope_nodes.size(); s_index++) {
		output_file << this->generic_scope_nodes[s_index]->id << endl;
	}

	for (int l_index = 0; l_index < (int)TRAIN_NEW_NUM_DATAPOINTS.size(); l_index++) {
		output_file << this->train_new_last_scores[l_index].size() << endl;
		for (list<double>::iterator it = this->train_new_last_scores[l_index].begin();
				it != this->train_new_last_scores[l_index].end(); it++) {
			output_file << *it << endl;
		}
	}

	output_file << this->predict_last_scores.size() << endl;
	for (list<double>::iterator it = this->predict_last_scores.begin();
			it != this->predict_last_scores.end(); it++) {
		output_file << *it << endl;
	}

	output_file << this->measure_last_scores.size() << endl;
	for (list<double>::iterator it = this->measure_last_scores.begin();
			it != this->measure_last_scores.end(); it++) {
		output_file << *it << endl;
	}

	if (this->predict_sum_samples >= BATCH_SIZE) {
		output_file << this->predict_sum_samples << endl;
	} else {
		output_file << 0 << endl;
	}

	output_file << this->predict_predict_average << endl;
	output_file << this->predict_actual_average << endl;
}

void Scope::load(ifstream& input_file,
				 Solution* parent_solution) {
	string node_counter_line;
	getline(input_file, node_counter_line);
	this->node_counter = stoi(node_counter_line);

	string num_nodes_line;
	getline(input_file, num_nodes_line);
	int num_nodes = stoi(num_nodes_line);
	for (int n_index = 0; n_index < num_nodes; n_index++) {
		string id_line;
		getline(input_file, id_line);
		int id = stoi(id_line);

		string type_line;
		getline(input_file, type_line);
		int type = stoi(type_line);
		switch (type) {
		case NODE_TYPE_NOOP:
			{
				NoopNode* noop_node = new NoopNode();
				noop_node->parent = this;
				noop_node->id = id;
				noop_node->load(input_file,
								parent_solution);
				this->nodes[noop_node->id] = noop_node;
			}
			break;
		case NODE_TYPE_ACTION:
			{
				ActionNode* action_node = new ActionNode();
				action_node->parent = this;
				action_node->id = id;
				action_node->load(input_file);
				this->nodes[action_node->id] = action_node;
			}
			break;
		case NODE_TYPE_SCOPE:
			{
				ScopeNode* scope_node = new ScopeNode();
				scope_node->parent = this;
				scope_node->id = id;
				scope_node->load(input_file,
								 parent_solution);
				this->nodes[scope_node->id] = scope_node;
			}
			break;
		case NODE_TYPE_BRANCH:
			{
				BranchNode* branch_node = new BranchNode();
				branch_node->parent = this;
				branch_node->id = id;
				branch_node->load(input_file,
								  parent_solution);
				this->nodes[branch_node->id] = branch_node;
			}
			break;
		}
	}

	this->obs_network = new ObsNetwork(input_file);
	this->start_score_network = new ScoreNetwork(input_file);

	string predict_stabilized_line;
	getline(input_file, predict_stabilized_line);
	this->predict_stabilized = stoi(predict_stabilized_line);

	string predict_rate_line;
	getline(input_file, predict_rate_line);
	this->predict_rate = stod(predict_rate_line);

	this->score_network = new ScoreNetwork(input_file);

	string num_child_scopes_line;
	getline(input_file, num_child_scopes_line);
	int num_child_scopes = stoi(num_child_scopes_line);
	for (int c_index = 0; c_index < num_child_scopes; c_index++) {
		string scope_id_line;
		getline(input_file, scope_id_line);
		this->child_scopes.push_back(parent_solution->scopes[stoi(scope_id_line)]);
	}

	string num_actions_line;
	getline(input_file, num_actions_line);
	int num_actions = stoi(num_actions_line);
	for (int a_index = 0; a_index < num_actions; a_index++) {
		string id_line;
		getline(input_file, id_line);
		int id = stoi(id_line);

		ActionNode* action_node = (ActionNode*)this->nodes[id];
		this->generic_action_nodes.push_back(action_node);
	}

	for (int s_index = 0; s_index < num_child_scopes; s_index++) {
		string id_line;
		getline(input_file, id_line);
		int id = stoi(id_line);

		ScopeNode* scope_node = (ScopeNode*)this->nodes[id];
		this->generic_scope_nodes.push_back(scope_node);
	}

	for (int l_index = 0; l_index < (int)TRAIN_NEW_NUM_DATAPOINTS.size(); l_index++) {
		this->train_new_last_scores.push_back(list<double>());

		string num_last_scores_line;
		getline(input_file, num_last_scores_line);
		int num_last_scores = stoi(num_last_scores_line);
		for (int e_index = 0; e_index < num_last_scores; e_index++) {
			string score_line;
			getline(input_file, score_line);
			this->train_new_last_scores[l_index].push_back(stod(score_line));
		}
	}

	string num_predict_last_scores_line;
	getline(input_file, num_predict_last_scores_line);
	int num_predict_last_scores = stoi(num_predict_last_scores_line);
	for (int e_index = 0; e_index < num_predict_last_scores; e_index++) {
		string score_line;
		getline(input_file, score_line);
		this->predict_last_scores.push_back(stod(score_line));
	}

	string num_measure_last_scores_line;
	getline(input_file, num_measure_last_scores_line);
	int num_measure_last_scores = stoi(num_measure_last_scores_line);
	for (int e_index = 0; e_index < num_measure_last_scores; e_index++) {
		string score_line;
		getline(input_file, score_line);
		this->measure_last_scores.push_back(stod(score_line));
	}

	string predict_sum_samples_line;
	getline(input_file, predict_sum_samples_line);
	this->predict_sum_samples = stoi(predict_sum_samples_line);

	string predict_predict_average_line;
	getline(input_file, predict_predict_average_line);
	this->predict_predict_average = stod(predict_predict_average_line);

	string predict_actual_average_line;
	getline(input_file, predict_actual_average_line);
	this->predict_actual_average = stod(predict_actual_average_line);
}

void Scope::link(Solution* parent_solution) {
	for (map<int, AbstractNode*>::iterator it = this->nodes.begin();
			it != this->nodes.end(); it++) {
		it->second->link(parent_solution);
	}
}

void Scope::save_for_display(ofstream& output_file) {
	int num_non_generic = 0;
	for (map<int, AbstractNode*>::iterator it = this->nodes.begin();
			it != this->nodes.end(); it++) {
		switch (it->second->type) {
		case NODE_TYPE_NOOP:
			num_non_generic++;
			break;
		case NODE_TYPE_ACTION:
			{
				ActionNode* action_node = (ActionNode*)it->second;
				if (!action_node->is_generic) {
					num_non_generic++;
				}
			}
			break;
		case NODE_TYPE_SCOPE:
			{
				ScopeNode* scope_node = (ScopeNode*)it->second;
				if (!scope_node->is_generic) {
					num_non_generic++;
				}
			}
			break;
		case NODE_TYPE_BRANCH:
			num_non_generic++;
			break;
		}
	}

	output_file << num_non_generic << endl;
	for (map<int, AbstractNode*>::iterator it = this->nodes.begin();
			it != this->nodes.end(); it++) {
		switch (it->second->type) {
		case NODE_TYPE_NOOP:
			output_file << it->first << endl;
			output_file << it->second->type << endl;
			it->second->save_for_display(output_file);
			break;
		case NODE_TYPE_ACTION:
			{
				ActionNode* action_node = (ActionNode*)it->second;
				if (!action_node->is_generic) {
					output_file << it->first << endl;
					output_file << it->second->type << endl;
					it->second->save_for_display(output_file);
				}
			}
			break;
		case NODE_TYPE_SCOPE:
			{
				ScopeNode* scope_node = (ScopeNode*)it->second;
				if (!scope_node->is_generic) {
					output_file << it->first << endl;
					output_file << it->second->type << endl;
					it->second->save_for_display(output_file);
				}
			}
			break;
		case NODE_TYPE_BRANCH:
			output_file << it->first << endl;
			output_file << it->second->type << endl;
			it->second->save_for_display(output_file);
			break;
		}
	}
}

ScopeHistory::ScopeHistory(Scope* scope) {
	this->scope = scope;
}

ScopeHistory::~ScopeHistory() {
	for (int h_index = 0; h_index < (int)this->node_histories.size(); h_index++) {
		delete this->node_histories[h_index];
	}
}

ScopeHistory* ScopeHistory::copy() {
	ScopeHistory* new_history = new ScopeHistory(this->scope);

	new_history->start_score = this->start_score;

	new_history->outer_node = this->outer_node;
	new_history->outer_state = this->outer_state;

	new_history->obs = this->obs;

	for (int h_index = 0; h_index < (int)this->node_histories.size(); h_index++) {
		new_history->node_histories.push_back(this->node_histories[h_index]->copy());
	}

	new_history->score_signal = this->score_signal;

	return new_history;
}
