<?php
require_once 'response.php';
require_once 'thread/model.php';

use parallel\Runtime;

class thread extends response
{
    private Runtime $runtime;
    private array $table;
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

    public function __construct()
    {
        parent::__construct();
    }
    public function create(int $id, callable $fun, array $meta): void
    {
        $model = new model();
        $runtime = new Runtime();
        $this->table[$id] = $runtime->run(function () {
            sleep(5); // 模拟耗时操作 
            echo "Done";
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
}
