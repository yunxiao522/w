<?php
require_once 'iteration.php';
require_once 'auto.php';
require_once 'distributed.php';
require_once 'w.php';
require_once 'thread.php';

class frame
{
    /**进度 */
    private int $progress;
    /**版本*/
    private int $versions;
    /**分布式 */
    public distributed $disperse;
    /**自动化 */
    private auto $auto;
    /**版本号文件 */
    private string $versionFile = './version';
    public function __construct(w $w)
    {
        echo '框架初始化' . PHP_EOL;
        $this->load();
        echo '注册分布式' . PHP_EOL;
        $this->disperse = new distributed($w->current_distributed_serial);
        echo '注册框架自动化' . PHP_EOL;
        $this->auto = new auto(new thread());
    }
    /**加载 */
    private function load()
    {
        /**加载版本号 */
        $this->versions = (int)file_get_contents($this->versionFile);
        echo '当前版本号 ' . $this->versions . PHP_EOL;
        /**修改框架状态 */
        $this->state = 1;
    }
    private function execute() {}
    /**迭代 */
    public function iterative() {}
    /**运行 */
    public function run()
    {
        var_dump(1);
        /**执行自动化运行分布式线程 */
        $this->auto;
    }
    /**进行 */
    public function conduct()
    {
        /**向自动化内注入执行 */
        // $this->auto->inject();
    }
    /**状态
     *  0,默认,1-开始,2-开始运行
     */
    public int $state {
        set(int $state) {
            $this->state = $state;
            echo '框架状改为' . $state . PHP_EOL;
            if ($this->state == 2) {
            }
        }
    }
}
