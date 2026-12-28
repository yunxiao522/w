<?php
require_once 'branch.php';
require_once 'thread.php';
require_once 'control.php';
class auto
{
    private array $event = [];
    private thread $thread;
    public function __construct(thread $thread)
    {
        /**加入线程 */
        $this->thread = $thread;
    }
    public function inject(int $tid, string $path, string $file)
    {
        var_dump($tid);
        // $this->thread->create(1, function () {}, []);
    }
    public function branch() {}
}
