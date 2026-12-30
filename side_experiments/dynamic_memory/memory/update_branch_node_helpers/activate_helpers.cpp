#include "update_branch_node.h"

using namespace std;

void UpdateBranchNode::step(vector<double>& obs,
							Wrapper* wrapper) {
	if (this->ramp == 0) {
		wrapper->update_node_contexts.back() = this->original_next_node;
		return;
	} else if (this->ramp < MAX_RAMP) {
		map<UpdateBranchNode*, bool>::iterator it = wrapper->update_ramp_tracker.find(this);
		if (it == wrapper->update_ramp_tracker.end()) {
			uniform_int_distribution<int> distribution(0, MAX_RAMP-1);
			bool is_on;
			if (distribution(generator) < this->ramp) {
				is_on = true;
			} else {
				is_on = false;
			}
			it = wrapper->update_ramp_tracker.insert({this, is_on}).first;
		}
		if (!it->second) {
			wrapper->update_node_contexts.back() = this->original_next_node;
			return;
		}
	}

	if (this->consec_original >= CONSEC_DEPRECATE_LIMIT) {
		wrapper->update_node_contexts.back() = this->original_next_node;
		return;
	}
	if (this->consec_branch >= CONSEC_DEPRECATE_LIMIT) {
		wrapper->update_node_contexts.back() = this->branch_next_node;
		return;
	}

	vector<double> parent_mem;
	if (wrapper->update_node_contexts.size() == 1) {
		parent_mem = wrapper->get_mem(wrapper->curr_x,
									  wrapper->curr_y);
	} else {
		parent_mem = wrapper->get_mem(wrapper->update_x_contexts[wrapper->update_x_contexts.size() - 2],
									  wrapper->update_y_contexts[wrapper->update_y_contexts.size() - 2]);
	}
	vector<double> local_mem = wrapper->get_mem(wrapper->update_x_contexts.back(),
												wrapper->update_y_contexts.back());

	bool is_branch;
	this->original_network->activate(obs,
									 parent_mem,
									 local_mem);
	double original_predicted = this->original_network->output->acti_vals[0];
	this->branch_network->activate(obs,
								   parent_mem,
								   local_mem);
	double branch_predicted = this->branch_network->output->acti_vals[0];
	if (branch_predicted >= original_predicted) {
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
		wrapper->update_node_context.back() = this->branch_next_node;
	} else {
		wrapper->update_node_context.back() = this->original_next_node;
	}
}
