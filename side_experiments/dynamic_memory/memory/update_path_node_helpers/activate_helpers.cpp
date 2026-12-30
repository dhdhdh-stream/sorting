#include "update_path_node.h"

using namespace std;

void UpdatePathNode::step(std::vector<double>& obs,
						  Wrapper* wrapper) {
	wrapper->update_node_contexts.push_back(this->path->nodes[0]);
	wrapper->update_x_contexts.push_back(wrapper->update_x_contexts.back());
	wrapper->update_y_contexts.push_back(wrapper->update_y_contexts.back());
}

void UpdatePathNode::exit_step(Wrapper* wrapper) {
	wrapper->update_node_contexts.pop_back();
	wrapper->update_x_contexts.pop_back();
	wrapper->update_y_contexts.pop_back();

	wrapper->update_node_contexts.back() = this->next_node;
}
