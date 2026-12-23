#include "noop_node.h"

#include <iostream>

#include "abstract_experiment.h"
#include "globals.h"
#include "network.h"
#include "predict_network.h"
#include "scope.h"

using namespace std;

NoopNode::NoopNode() {
	this->type = NODE_TYPE_NOOP;

	this->curr_num_instances = 0;
}

NoopNode::~NoopNode() {
	for (int e_index = 0; e_index < (int)this->experiments.size(); e_index++) {
		delete this->experiments[e_index];
	}
}

void NoopNode::copy_from(NoopNode* original,
						 Solution* parent_solution) {
	this->next_node_id = original->next_node_id;

	this->average_instances_per_hit = original->average_instances_per_hit;
	this->average_instances_per_run = original->average_instances_per_run;
	this->val_average = original->val_average;

	this->predict_rate = original->predict_rate;

	this->ancestor_ids = original->ancestor_ids;
}

void NoopNode::save(ofstream& output_file) {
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

void NoopNode::load(ifstream& input_file,
				   Solution* parent_solution) {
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

void NoopNode::link(Solution* parent_solution) {
	if (this->next_node_id == -1) {
		this->next_node = NULL;
	} else {
		this->next_node = this->parent->nodes[this->next_node_id];
	}
}

void NoopNode::save_for_display(ofstream& output_file) {
	output_file << this->next_node_id << endl;
}

NoopNodeHistory::NoopNodeHistory(NoopNode* node) {
	this->node = node;
}

AbstractNodeHistory* NoopNodeHistory::copy() {
	NoopNode* noop_node = (NoopNode*)this->node;
	NoopNodeHistory* new_history = new NoopNodeHistory(noop_node);

	new_history->state = this->state;
	new_history->obs = this->obs;

	return new_history;
}
