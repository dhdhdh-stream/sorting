#ifndef SOLUTION_WRAPPER_H
#define SOLUTION_WRAPPER_H

#include <map>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include <Eigen/Dense>

class AbstractExperiment;
class AbstractExperimentHistory;
class AbstractExperimentState;
class AbstractNode;
class BranchNode;
class Problem;
class ProblemType;
class Scope;
class ScopeHistory;
class Solution;

const int RUN_TYPE_EXISTING = 0;
const int RUN_TYPE_EXPLORE = 1;
const int RUN_TYPE_PREDICT = 2;

class SolutionWrapper {
public:
	Solution* solution;
	Solution* previous_solution;
	/**
	 * - simply reset when training unstable
	 *   - clearing momentum, adding noise, clipping all don't protect against random exploding gradients
	 */
	Solution* best_solution;

	int iters_since_update;
	std::vector<std::string> logs;
	int num_predict_hits;
	int num_predict_misses;

	std::vector<int> experiment_iters;
	/**
	 * - fully reset experiments every so often
	 *   - to enable experiments in different places
	 */

	/**
	 * - run variables
	 */
	std::vector<ScopeHistory*> scope_histories;
	std::vector<AbstractNode*> node_context;
	std::vector<AbstractExperimentState*> experiment_context;
	std::vector<std::vector<AbstractNode*>> remaining_predict;

	std::vector<Eigen::VectorXf> states;

	int num_actions;

	std::vector<std::map<BranchNode*, bool>> ramp_tracker;

	int run_type;
	int experiment_index;
	std::vector<std::map<AbstractExperiment*, AbstractExperimentHistory*>> experiment_histories;

	bool allow_predict;
	bool in_predict;

	std::vector<ScopeHistory*> run_predict_scope_histories;
	std::vector<int> run_predict_indexes;
	std::vector<bool> run_predict_is_existing;

	std::vector<Scope*> predict_scopes;
	std::vector<double> predict_scores;

	int train_iter_index;

	Problem* problem;

	#if defined(MDEBUG) && MDEBUG
	int run_index;
	unsigned long starting_run_seed;
	unsigned long curr_run_seed;
	#endif /* MDEBUG */

	SolutionWrapper(ProblemType* problem_type);
	SolutionWrapper(std::string path,
					std::string name);
	~SolutionWrapper();

	void init(std::vector<double> obs);
	std::pair<bool,int> step(std::vector<double> obs);
	void end();

	void experiment_init(std::vector<double> obs);
	std::pair<bool,int> experiment_step(std::vector<double> obs);
	void experiment_end(double result);

	bool is_done();

	void clean_scopes();

	void combine(std::string other_path,
				 std::string other_name,
				 int starting_num_scopes);

	void save(std::string path,
			  std::string name);

	void save_for_display(std::string path,
						  std::string name);
};

#endif /* SOLUTION_WRAPPER_H */