#include "wrapper.h"

using namespace std;

void Wrapper::init(vector<double> obs) {
	save_obs(obs);

	this->update_node_contexts.push_back(this->memory->start_update_path->nodes[0]);
	this->update_x_contexts.push_back(this->curr_x);
	this->update_y_contexts.push_back(this->curr_y);
	while (true) {
		if (this->update_node_contexts.back() == NULL) {
			if (this->update_node_contexts.size() == 1) {
				break;
			} else {
				UpdatePathNode* update_path_node = (UpdatePathNode*)this->update_node_contexts[this->update_node_contexts.size() - 2];
				update_path_node->exit_step(this);
			}
		} else {
			this->update_node_contexts.back()->step(obs,
													this);
		}
	}
	this->update_node_contexts.clear();
	this->update_x_contexts.clear();
	this->update_y_contexts.clear();
}

void Wrapper::step(int action,
				   vector<double> obs) {
	this->action_node_context = this->memory->generic_action_paths[action]->nodes[0];
	while (true) {
		if (this->action_node_context == NULL) {
			break;
		} else {
			this->action_node_context->step(this);
		}
	}

	this->obs_node_context = this->memory->generic_obs_paths[action]->nodes[0];
	while (true) {
		if (this->obs_node_context == NULL) {
			break;
		} else {
			this->obs_node_context->step(obs,
										 this);
		}
	}

	save_obs(obs);

	this->update_node_contexts.push_back(this->memory->generic_update_paths[action]->nodes[0]);
	this->update_x_contexts.push_back(this->curr_x);
	this->update_y_contexts.push_back(this->curr_y);
	while (true) {
		if (this->update_node_contexts.back() == NULL) {
			if (this->update_node_contexts.size() == 1) {
				break;
			} else {
				UpdatePathNode* update_path_node = (UpdatePathNode*)this->update_node_contexts[this->update_node_contexts.size() - 2];
				update_path_node->exit_step(this);
			}
		} else {
			this->update_node_contexts.back()->step(obs,
													this);
		}
	}
	this->update_node_contexts.clear();
	this->update_x_contexts.clear();
	this->update_y_contexts.clear();
}
