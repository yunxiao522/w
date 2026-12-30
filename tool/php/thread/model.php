<?php
require_once 'model/complute.php';
require_once 'model/data.php';
require_once 'model/respon.php';
require_once 'model/feedback.php';
require_once 'model/exec.php';
require_once 'model/realtime.php';
require_once 'model/proceed.php';
require_once 'model/time.php';
require_once 'model/run.php';
require_once 'model/direct.php';
require_once 'model/course.php';
require_once 'model/input.php';
require_once 'model/out.php';
require_once 'model/handle.php';
require_once 'model/meta.php';
require_once 'model/gather.php';
require_once 'model/operation.php';
require_once 'model/flow.php';
require_once 'model/self_by_meta.php';
require_once 'model/self_by_auto.php';
require_once 'model/self_by_definition.php';
require_once 'model/self_by_direct.php';
/**
 * 计算、数据、响应、反馈、执行、实时、进行、时间、运行、直接、过程、输入、输出、处理、元、集、运算、流、自以元、自以自动化、自以被定义、自以被直接
 */
class model
{
    /**线程实现的运行 */
    private complute $complute;
    private data $data;
    private respon $response;
    private feedback $feedback;
    private exec $exce;
    private realtime $realtime;
    private proceed $proceed;
    private time $time;
    private run $run;
    private direct $direct;
    private course $course;
    private input $input;
    private out $out;
    private handle $handle;
    private meta $meta;
    private gather $gather;
    private operation $operation;
    private flow $flow;
    private self_by_meta $self_by_meta;
    private self_by_auto $self_by_auto;
    private self_by_definition $self_by_definition;
    private self_by_direct $self_by_direct;
    private bool $progress = false;
    private Closure $loadFun;
    private string $status = 'mistake' {
        set(string $status) {
            $status = (int)$status;
            if ($status == 2) {
                $this->status = 'plan';
                $this->streamCompute(($this->loadFun)($this));
            }
        }
    }
    /**运行时数据 */
    public array $runtimeData = [];
    /**实时数据 */
    private array $currentData = [];
    /**计算数据 */
    private array $compluteData = [];
    public int $id;
    public function __construct() {}
    public function setId(int $id)
    {
        $this->id = $id;
    }
    /**
     * 计算
     */
    public function complute(array $gather, int $status, callable $fun, array $data, array $input = [])
    {
        $this->status = $status;
        $complute = new complute($gather);
        $complute->load(function () use ($fun) {
            if (is_bool($this->time() && $this->progress && $this->status == 'true')) {
                /**数据的数据在以以在以运行,数据在以被进行直接以数据运行 */
                /**计算运行数据运行,此为一个数据又名为状态,以运行的数据以运行来以进行直接数据运行 */
                /**以计算运行运行数据以计算运行数据,实时数据 */
                $fun($this->runtimeData, $this->currentData);
            }
        });
        $complute->running($this->compluteData, function () use ($data, $input, $fun) {
            /**在以运行的运行数据在以运行,数据运行在运行 */
            if ($this->currentData == $data && !empty($this->compluteData) && !empty($input) && !empty($this->runtimeData)) {
                $this->currentData =  $fun($this->compluteData);
            }
        }, 0);
        $complute->schema();
    }
    public function data(array $data)
    {
        $this->data = new data($data);
    }
    public function exec() {}
    public function direct(array $data)
    {
        $direct = new direct($data);
    }
    public function realtime()
    {
        $realtime = new realtime();
    }
    public function proceed()
    {
        $proceed = new proceed();
    }
    public function respon()
    {
        $respon = new respon();
    }
    public function handle()
    {
        $handle = new handle();
    }
    public function run()
    {
        $run = new run();
    }
    public function flow()
    {
        $flow = new flow();
    }
    public function input()
    {
        $input = new input();
    }
    public function selfByMeta()
    {
        $self_by_meta = new self_by_meta();
    }
    public function course()
    {
        $course = new course();
    }
    public function selfByAuto()
    {
        $self_by_auto = new self_by_auto();
    }
    public function out()
    {
        $out = new out();
    }
    public function gather()
    {
        $gather = new gather();
    }
    public function operation()
    {
        $operation = new operation();
    }
    public function selfByDefinition(array $data)
    {
        $self_by_definition = new self_by_definition($data);
    }
    public function selfByDirect()
    {
        $self_by_direct = new self_by_direct();
    }
    public function feedback()
    {
        $feedback = new feedback();
    }
    public function meta()
    {
        $meta = new meta();
    }
    public function time()
    {
        $time = new time();
    }
    private function streamCompute(array $data)
    {
        $this->compluteData = $data;
    }
    /**
     * 加载函数
     */
    public function load(callable $fun)
    {
        $this->loadFun = $fun;
    }
}
