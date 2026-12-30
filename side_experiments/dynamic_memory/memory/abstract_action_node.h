#ifndef ABSTRACT_ACTION_NODE_H
#define ABSTRACT_ACTION_NODE_H

const int ACTION_NODE_TYPE_START = 0;
const int ACTION_NODE_TYPE_MOVE = 1;
const int ACTION_NODE_TYPE_BRANCH = 2;

class AbstractActionNode {
public:
	int type;

	int id;

	virtual ~AbstractActionNode() {};

	virtual void step(Wrapper* wrapper) = 0;
};

#endif /* ABSTRACT_ACTION_NODE_H */