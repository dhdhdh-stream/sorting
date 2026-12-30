#ifndef ACTION_PATH_H
#define ACTION_PATH_H

class ActionPath {
public:
	int node_counter;
	std::map<int, AbstractActionNode*> nodes;

	
};

#endif /* ACTION_PATH_H */