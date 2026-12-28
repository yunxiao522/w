<?php

use parallel\Runtime;

class ThreadManager
{
    private array $futures = [];
    private array $runtimes = [];

    public function create(int $id, callable $fun): void
    {
        $runtime = new Runtime();
        // 1. 提交任务，获取 Future
        $future = $runtime->run($fun);

        // 2. 保存引用，防止被垃圾回收，并便于后续检查状态
        $this->futures[$id] = $future;
        $this->runtimes[$id] = $runtime;
    }

    // 可选：非阻塞检查任务是否完成
    public function isDone(int $id): bool
    {
        return isset($this->futures[$id]) && $this->futures[$id]->done();
    }
}
