<?php
require_once 'ThreadManager.php';

echo '1';
// 使用
$manager = new ThreadManager();

echo "Start\n";

// 这两行执行非常快，不会堵塞
$manager->create(1, function () {
    sleep(15);
    echo "Task 1\n";
});
$manager->create(2, function () {
    sleep(5);
    echo "Task 2\n";
});

echo "Main process continues immediately...\n";

// 主进程可以做其他事，或者轮询状态
while (!$manager->isDone(1) || !$manager->isDone(2)) {
    usleep(100000); // 短暂休眠，避免 CPU 空转
}
echo "All tasks finished.\n";
