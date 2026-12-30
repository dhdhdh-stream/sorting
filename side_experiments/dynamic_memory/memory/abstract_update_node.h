#ifndef ABSTRACT_UPDATE_NODE_H
#define ABSTRACT_UPDATE_NODE_H

const int UPDATE_NODE_TYPE_START = 0;
const int UPDATE_NODE_TYPE_MOVE = 1;
const int UPDATE_NODE_TYPE_BRANCH = 2;
const int UPDATE_NODE_TYPE_UPDATE = 3;
const int UPDATE_NODE_TYPE_PATH = 4;

class AbstractUpdateNode {
public:
	int type;

	int id;

	virtual ~AbstractUpdateNode() {};

	virtual void step(std::vector<double>& obs,
					  Wrapper* wrapper) = 0;
};

#endif /* ABSTRACT_UPDATE_NODE_H */