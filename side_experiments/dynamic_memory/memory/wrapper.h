/**
 * - step order:
 *   - start save obs
 *   - start update
 * 
 *   - action step
 *   - obs step
 *   - save obs
 *   - update
 */

#ifndef WRAPPER_H
#define WRAPPER_H

const int CAPTURE_WINDOW = 2;
const int PROCESS_WINDOW = 1;

class Wrapper {
public:
	Memory* memory;

	std::map<int, std::map<int, std::pair<double,int>>> data;
	int curr_x;
	int curr_y;

	AbstractActionNode* action_node_context;
	AbstractObsNode* obs_node_context;
	std::vector<AbstractUpdateNode*> update_node_contexts;
	std::vector<int> update_x_contexts;
	std::vector<int> update_y_contexts;

	bool skip_obs;

	double sum_misguess;
	int count;

	std::map<ActionBranchNode*, bool> action_ramp_tracker;
	std::map<ObsBranchNode*, bool> obs_ramp_tracker;
	std::map<UpdateBranchNode*, bool> update_ramp_tracker;

	#if defined(MDEBUG) && MDEBUG
	int run_index;
	unsigned long starting_run_seed;
	unsigned long curr_run_seed;
	#endif /* MDEBUG */



	void init(std::vector<double> obs);
	void step(int action,
			  std::vector<double> obs);
	void end();

	void experiment_init(std::vector<double> obs);
	void experiment_step(int action,
						 std::vector<double> obs);
	void experiment_end();

	std::vector<double> get_mem(int x, int y);

	double calc_misguess(std::vector<double> obs);

	void save_obs(std::vector<double>& obs);

	void update_mem(std::vector<double>& vals,
					int priority);

	double get_mem_helper(int x, int y);
	void save_obs_helper(int x, int y, double obs);
	void update_mem_helper(int x, int y, double val, int priority);
};

#endif /* WRAPPER_H */