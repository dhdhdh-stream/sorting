#include "update_update_node.h"

using namespace std;

void UpdateUpdateNode::step(vector<double>& obs,
							Wrapper* wrapper) {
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

	vector<double> update_vals;
	this->update_network->activate(obs,
								   parent_mem,
								   local_mem,
								   update_vals);

	wrapper->update_mem(update_vals,
						this->priority);

	wrapper->update_node_contexts.back() = this->next_node;
}
