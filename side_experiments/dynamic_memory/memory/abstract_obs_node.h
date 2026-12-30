#ifndef ABSTRACT_OBS_NODE_H
#define ABSTRACT_OBS_NODE_H

const int MEM_NODE_TYPE_START = 0;
const int MEM_NODE_TYPE_MOVE = 1;
const int MEM_NODE_TYPE_BRANCH = 2;

class AbstractObsNode {
public:
	int type;

	int id;

	virtual ~AbstractObsNode() {};

	virtual void step(std::vector<double>& obs,
					  Wrapper* wrapper) = 0;
};

#endif /* ABSTRACT_OBS_NODE_H */