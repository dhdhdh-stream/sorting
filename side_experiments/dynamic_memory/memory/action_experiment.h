/**
 * - do not take corresponding obs step when evaluating
 */

#ifndef ACTION_EXPERIMENT_H
#define ACTION_EXPERIMENT_H

class ActionExperiment {
public:
	AbstractActionNode* node_context;
	bool is_branch;

	int state;
	int state_iter;

	std::vector<std::vector<double>> existing_mem_histories;
	std::vector<double> existing_target_val_histories;

	ActionNetwork* existing_network;

	std::vector<int> best_path;
	AbstractActionNode* best_exit_next_node;

	std::vector<std::vector<double>> new_mem_histories;
	std::vector<double> new_target_val_histories;

	ActionNetwork* new_network;

	double sum_vals;


};

#endif /* ACTION_EXPERIMENT_H */