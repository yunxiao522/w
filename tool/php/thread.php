<?php

use parallel\Runtime;

class thread
{
    private Runtime $runtime;
    private array $table;
    public function __construct() {}
    public function create(int $id, callable $fun, array $meta): void
    {
        $runtime = new Runtime();
        $this->table[$id] = $runtime->run(function () {
            sleep(5); // 模拟耗时操作 
            echo "Done";
        });
    }
}
