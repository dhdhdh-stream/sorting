#ifndef MEMORY_H
#define MEMORY_H

class Memory {
public:
	UpdatePath* start_update_path;

	std::vector<ActionPath*> generic_action_paths;
	std::vector<ObsPath*> generic_obs_paths;
	std::vector<UpdatePath*> generic_update_paths;

	PredictNetwork* predict_network;

	int priority_counter;

	
};

#endif /* MEMORY_H */