/**
 * - simply don't worry about previous mem val
 */

#ifndef UPDATE_PATH_H
#define UPDATE_PATH_H

class UpdatePath {
public:
	int node_counter;
	std::map<int, AbstractUpdateNode*> nodes;

	int priority;
	UpdateNetwork* update_network;

	
};

#endif /* UPDATE_PATH_H */