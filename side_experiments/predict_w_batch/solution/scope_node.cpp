#include "scope_node.h"

#include <iostream>

#include "abstract_experiment.h"
#include "constants.h"
#include "globals.h"
#include "predict_network.h"
#include "scope.h"
#include "solution.h"
#include "transition_network.h"

using namespace std;

ScopeNode::ScopeNode() {
	this->type = NODE_TYPE_SCOPE;

	this->curr_num_instances = 0;
}

ScopeNode::~ScopeNode() {
	delete this->in_network;

	delete this->out_network;

	delete this->predict_network;

	for (int e_index = 0; e_index < (int)this->experiments.size(); e_index++) {
		delete this->experiments[e_index];
	}
}

void ScopeNode::copy_from(ScopeNode* original,
						  Solution* parent_solution) {
	this->is_generic = original->is_generic;

	this->in_network = new TransitionNetwork(original->in_network);

	this->scope = parent_solution->scopes[original->scope->id];

	this->out_network = new TransitionNetwork(original->out_network);

	this->predict_network = new PredictNetwork(original->predict_network);

	this->next_node_id = original->next_node_id;

	this->average_instances_per_hit = original->average_instances_per_hit;
	this->average_instances_per_run = original->average_instances_per_run;
	this->val_average = original->val_average;

	this->predict_rate = original->predict_rate;

	this->ancestor_ids = original->ancestor_ids;
}

void ScopeNode::save(ofstream& output_file) {
	output_file << this->is_generic << endl;

	this->in_network->save(output_file);

	output_file << this->scope->id << endl;

	this->out_network->save(output_file);

	this->predict_network->save(output_file);

	output_file << this->next_node_id << endl;

	output_file << this->average_instances_per_hit << endl;
	output_file << this->average_instances_per_run << endl;
	output_file << this->val_average << endl;

	output_file << this->predict_rate << endl;

	output_file << this->ancestor_ids.size() << endl;
	for (int a_index = 0; a_index < (int)this->ancestor_ids.size(); a_index++) {
		output_file << this->ancestor_ids[a_index] << endl;
	}
}

void ScopeNode::load(ifstream& input_file,
					 Solution* parent_solution) {
	string is_generic_line;
	getline(input_file, is_generic_line);
	this->is_generic = stoi(is_generic_line);

	this->in_network = new TransitionNetwork(input_file);

	string scope_id_line;
	getline(input_file, scope_id_line);
	this->scope = parent_solution->scopes[stoi(scope_id_line)];

	this->out_network = new TransitionNetwork(input_file);

	this->predict_network = new PredictNetwork(input_file);

	string next_node_id_line;
	getline(input_file, next_node_id_line);
	this->next_node_id = stoi(next_node_id_line);

	string average_instances_per_hit_line;
	getline(input_file, average_instances_per_hit_line);
	this->average_instances_per_hit = stod(average_instances_per_hit_line);

	string average_instances_per_run_line;
	getline(input_file, average_instances_per_run_line);
	this->average_instances_per_run = stod(average_instances_per_run_line);

	string val_average_line;
	getline(input_file, val_average_line);
	this->val_average = stod(val_average_line);

	string predict_rate_line;
	getline(input_file, predict_rate_line);
	this->predict_rate = stod(predict_rate_line);

	string num_ancestors_line;
	getline(input_file, num_ancestors_line);
	int num_ancestors = stoi(num_ancestors_line);
	for (int a_index = 0; a_index < num_ancestors; a_index++) {
		string ancestor_id_line;
		getline(input_file, ancestor_id_line);
		this->ancestor_ids.push_back(stoi(ancestor_id_line));
	}
}

void ScopeNode::link(Solution* parent_solution) {
	if (this->next_node_id == -1) {
		this->next_node = NULL;
	} else {
		this->next_node = this->parent->nodes[this->next_node_id];
	}
}

void ScopeNode::save_for_display(ofstream& output_file) {
	output_file << this->scope->id << endl;

	output_file << this->next_node_id << endl;
}

ScopeNodeHistory::ScopeNodeHistory(ScopeNode* node) {
	this->node = node;

	this->scope_history = NULL;
}

ScopeNodeHistory::~ScopeNodeHistory() {
	if (this->scope_history != NULL) {
		delete this->scope_history;
	}
}

AbstractNodeHistory* ScopeNodeHistory::copy() {
	ScopeNode* scope_node = (ScopeNode*)this->node;
	ScopeNodeHistory* new_history = new ScopeNodeHistory(scope_node);

	new_history->state = state;
	new_history->obs = obs;

	new_history->scope_history = NULL;
	new_history->end_inner_state = this->end_inner_state;

	return new_history;
}

TrainScopeNodeHistory::TrainScopeNodeHistory(ScopeNode* node) {
	this->node = node;

	this->out_network_history = NULL;
}

TrainScopeNodeHistory::~TrainScopeNodeHistory() {
	if (this->out_network_history != NULL) {
		delete this->out_network_history;
	}
}

TrainPredictScopeNodeHistory::TrainPredictScopeNodeHistory(ScopeNode* node) {
	this->node = node;
}

TrainPredictScopeNodeHistory::~TrainPredictScopeNodeHistory() {
	delete this->predict_network_history;
}
