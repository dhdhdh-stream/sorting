#ifndef OBS_EXPERIMENT_H
#define OBS_EXPERIMENT_H

class ObsExperiment {
public:
	AbstractObsNode* node_context;
	bool is_branch;

	int state;
	int state_iter;

	std::vector<std::vector<double>> existing_obs_histories;
	std::vector<std::vector<double>> existing_mem_histories;
	std::vector<double> existing_target_val_histories;

	ObsNetwork* existing_network;

	std::vector<int> best_path;
	AbstractObsNode* best_exit_next_node;

	std::vector<std::vector<double>> new_obs_histories;
	std::vector<std::vector<double>> new_mem_histories;
	std::vector<double> new_target_val_histories;

	ObsNetwork* new_network;

	double sum_vals;


};

#endif /* OBS_EXPERIMENT_H */