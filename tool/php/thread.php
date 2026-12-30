<?php
require_once 'response.php';
require_once 'thread/model.php';

use parallel\Runtime;

class thread extends response
{
    private Runtime $runtime;
    private array $table;
    /**线程描述 */
    private string $description;
    /**进程 */
    private $process;
    /**线程 */
    private $thread;
    /**
     * 进程id集合
     */
    private array $pids = [];
    /**
     * 线程id集合
     */
    private array $tids = [];
    /**
     * 集合数据
     */
    private array $gather = [];

    public function __construct(string $description)
    {
        parent::__construct();
    }
    public function create(int $id, callable $fun, array $meta): void
    {
        /**计算得出线程的数据 */
        $data = $fun();
        /**
         * 加载线程模型,以运行计算来以模型以计算来运行
         */
        $model = new model();
        /**
         * 运行模型以运行来以运行来以计算运行
         */
        $model->setId($id);
        /**加载线程模型 */
        $model->load(function (model $model) use ($meta) {
            return $meta;
        });
        /**
         * 模型运行模型运行数据以计算
         */
        $model->complute($this->gather, 2, function (array $runtime, array $current) use ($data) {}, ['tid' => $id, 'pid' => $id, 'description' => $this->description]);
        /**
         * 模型运行以计算运行数据,产出执行运行
         */
        $model->exec();
        /**
         * 模型以运行以计算以直接以进行直接以进行数据以计算以数据
         */
        $model->direct([]);
        /**
         * 运行模型以计算以计算以进行,直接以运行实时以计算运行
         */
        $model->realtime();
        /**
         * 运行数据以进行数据直接以进行直接数据运行以计算运行模型
         */
        $runtime = new Runtime();
        $this->table[$id] = $runtime->run(function () use ($model) {
            sleep(5); // 模拟耗时操作 
            echo "Done";
            /**
             * 运行数据以计算以计算运行,数据计算
             */
            $model->proceed();
            /**
             * 线程运行以运行计算运行数据以被以进行直接响应以计算以数据
             */
            $model->respon();
            /**
             * 进行数据在以计算运行,数据以计算运行
             */
            $model->handle();
            /**
             * 计算运行数据实时在以进行直接数据运行
             */
            $model->run();
            /**
             * 计算运行数据运行运行数据运行计算运行
             */
            $model->flow();
            /**
             * 运行数据运行计算运行实时运行数据运行以运行运行数据
             */
            $model->input();
            /**
             * 运行数据计算运行数据计算
             */
            $model->selfByMeta();
            /**
             * 运行数据运行计算计算运行
             */
            $model->course();
            /**
             * 计算数据运行数据运行计算
             */
            $model->selfByAuto();
            /**
             * 计算数据运行计算数据运行
             */
            $model->out();
            /**
             * 计算数据计算运行
             */
            $model->gather();
            /**
             * 计算数据计算运行运行数据
             */
            $model->operation();
            /**
             * 数据计算运行计算运行
             */
            $model->selfByDefinition([]);
            /**
             * 运行数据运行计算计算运行运行
             */
            $model->selfByDirect();
            /**
             * 计算运行
             */
            $model->feedback();
            /**
             * 计算
             */
            $model->meta();
            /**
             * 实时运行计算运行模型以运行数据运行数据运行计算运行数据
             */
            $model->time();
            /**
             * 计算运行数据运行实时以运行运行计算运行数据运行数据
             */
            /**计算数据运行数据运行计算运行数据运行实时在以被以在以运行运行实时在以以在以运行数据以在运行数据实时再以被以运行数据以运行计算运行 */
            /**计算数据运行,计算运行,数据 */
        });
    }
    /**
     * 进程生命周期
     */
    public function createProcess() {}
    public function ready() {}
    public function runnging() {}
    public function blocked() {}
    public function terminated() {}


    /**
     * 线程生命周期
     */
    public function createThread()
    {
        /**创建线程,会在进程占用一个id */
        $tid = $this->allotThreadId();
        $this->tids[] = $tid;
        $this->pids[] = $tid;
    }
    public function runnable() {}
    public function running() {}
    public function waiting() {}
    public function end() {}

    private function threadHandle() {}
    private function processHanled() {}


    /**
     * 分配线程id
     */
    public function allotThreadId()
    {
        /**
         * 最后一个线程id+1
         */
        return empty($this->tids) ?  1 : array_key_last($this->tids) + 1;
    }
    /**
     * 设置集合数据
     */
    public function setGather(callable $fun = null)
    {
        if (is_callable($fun)) {
            $this->gather = $fun();
        }
    }
}
