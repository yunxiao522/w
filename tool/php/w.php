<?php
require_once 'auto.php';
require_once 'folder.php';
require_once 'file.php';
require_once 'branch.php';
require_once 'tool.php';
require_once 'frame.php';
require_once 'thread.php';

class w
{
    private $fd;
    /**工作目录*/
    private string $work_folder = '../../';
    /**排除不在监听范围内的目录*/
    private array $exclude_folder = ['../../.git', '../../tool', '../../.github'];
    /**工作区 */
    private array $work_space = [];
    /**分支集 */
    private array $branch = [];
    /**框架 */
    private frame $frame;
    /**线程 */
    private thread $thread;
    /**自动化类 */
    private auto $auto;
    public function __construct()
    {
        echo 'w语言工程开始' . PHP_EOL;
        $this->init();
    }
    /**初始化函数 */
    private function init()
    {
        /**初始化框架 */
        $this->frame = new frame();
        /**初始化线程 */
        $this->thread = new thread();
        /**初始自动化 */
        $this->auto = new auto($this->thread);
        /**开始监听 */
        $this->watch();
    }
    /**监听函数 */
    private function watch()
    {
        $this->watchFile();
        /**执行自动化-检查分支是否存在 */
        $this->auto;
    }
    /**监听文件 */
    private function watchFile(): void
    {
        $this->fd = inotify_init();
        $iterator = new RecursiveIteratorIterator(
            new RecursiveDirectoryIterator($this->work_folder, FilesystemIterator::SKIP_DOTS),
            RecursiveIteratorIterator::SELF_FIRST
        );
        echo '开始监听文件' . PHP_EOL;
        (new folder($this->work_folder, $this->fd))->addWatch();
        foreach ($iterator as $fileInfo) {
            if ($fileInfo->isDir()) {
                $folderName = $fileInfo->getPathname();
                if (!in_array(preg_replace('#^((?:\.\.?/)*[^/]+).*$#', '$1', str_replace('\\', '/', $folderName)), $this->exclude_folder)) {
                    $folder_inotify_id = (new folder($folderName, $this->fd))->addWatch();
                    /**处理分支 */
                    // $this->handleBranch($folder_inotify_id, $folderName);
                    /**添加文件夹监听 */
                    $this->work_space[$folder_inotify_id] = $folderName;
                }
            }
        }
        echo '启动工作台' . PHP_EOL;
        $this->workBench();
        while (true) {
            $events = inotify_read($this->fd);
            if ($events) {
                foreach ($events as $event) {
                    var_dump($event);
                    $this->auto->inject($event['wd'], $this->work_space[$event['wd']], $event['name']);
                }
            }
        }
    }
    /**处理分支 */
    private function handleBranch(int $bid, string $folderName)
    {
        if (count(explode('/', substr($folderName, strlen($this->work_folder)))) === 1) {
        } else {
            (new branch($folderName, 'feature', $this->work_folder))->create();
        };
        // $this->branch[$bid] = $folderName;
    }
    private function handleThread() {}
    /**处理工作区域 */
    private function workBench()
    {
        /**初始化框架 */
    }
}

new w();
