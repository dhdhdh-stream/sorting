/**
 * - cannot drive innovation
 * 
 * TODO: don't use until predict stabilized
 */

#ifndef PREDICT_EXPERIMENT_H
#define PREDICT_EXPERIMENT_H

#include "abstract_experiment.h"

class Network;

const int PREDICT_EXPERIMENT_STATE_TRAIN_EXISTING = 0;
const int PREDICT_EXPERIMENT_STATE_MEASURE = 1;

class PredictExperimentHistory;
class PredictExperiment : public AbstractExperiment {
public:
	std::vector<Eigen::VectorXf> existing_state_histories;
	std::vector<std::vector<double>> existing_obs_histories;
	std::vector<double> existing_target_val_histories;

	std::vector<double> start_score_histories;

	Network* existing_score_network;

	std::vector<int> best_step_types;
	std::vector<int> best_indexes;

	Network* new_score_network;

	Network* base_network;

	double sum_vals;

	PredictExperiment(SolutionWrapper* wrapper,
					  int experiment_index,
					  Scope* scope_context,
					  AbstractNode* node_context,
					  bool is_branch,
					  AbstractNode* exit_next_node);
	~PredictExperiment();

	void experiment_check_activate(std::vector<double>& obs,
								   SolutionWrapper* wrapper);
	void experiment_step(std::vector<double>& obs,
						 int& action,
						 bool& is_next,
						 SolutionWrapper* wrapper);
	void experiment_step_callback(std::vector<double>& obs,
								  SolutionWrapper* wrapper);
	void experiment_exit_step(std::vector<double>& obs,
							  SolutionWrapper* wrapper);
	void backprop(double target_val,
				  AbstractExperimentHistory* history,
				  SolutionWrapper* wrapper);

	void train_existing_check_activate(std::vector<double>& obs,
									   PredictExperimentHistory* history,
									   SolutionWrapper* wrapper);
	void train_existing_backprop(double target_val,
								 PredictExperimentHistory* history,
								 SolutionWrapper* wrapper);

	bool predict_cycle();

	void measure_check_activate(std::vector<double>& obs,
								PredictExperimentHistory* history,
								SolutionWrapper* wrapper);
	void measure_step(std::vector<double>& obs,
					  int& action,
					  bool& is_next,
					  SolutionWrapper* wrapper);
	void measure_callback(std::vector<double>& obs,
						  SolutionWrapper* wrapper);
	void measure_exit_step(std::vector<double>& obs,
						   SolutionWrapper* wrapper);
	void measure_backprop(double target_val,
						  PredictExperimentHistory* history,
						  SolutionWrapper* wrapper);

	void backprop(Eigen::VectorXf& state,
				  std::vector<double>& obs,
				  double target_val);
	void update();

	void add(SolutionWrapper* wrapper);
};

class PredictExperimentHistory : public AbstractExperimentHistory {
public:
	std::vector<Eigen::VectorXf> state_histories;
	std::vector<std::vector<double>> obs_histories;
	std::vector<ScopeHistory*> scope_histories;

	PredictExperimentHistory(PredictExperiment* experiment);
};

class PredictExperimentState : public AbstractExperimentState {
public:
	int step_index;

	PredictExperimentState(PredictExperiment* experiment);
};

#endif /* PREDICT_EXPERIMENT_H */