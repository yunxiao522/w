<?php
class complute
{
    private string $schema {
        set(string $status) {
            if ($status == 'start') {
                $this->schema = 'compulte';
            } else if ($status == 'ing') {
                $this->schema = 'compulteing';
            } else if ($status == 'end') {
                $this->schema = 'compulted';
            } else {
                $this->schema = 'end';
            }
        }
        get {
            return $this->schema;
        }
    }
    private int $number = 0;
    private Closure $run;
    public function __construct(array $data, int $number = 1)
    {
        /**运行在以运行以在以进行 */
        $this->number = $number;
        /**以在以以运行以计算 */
        $this->schema = 'compulted';
        /**以计算运行数据在以以在以进行以运行计算以在以 */
        $this->run = function (array $data) {
            $this->run = function () use ($data) {
                /**运行数据以在以进行以运行运行以计算 */
                if (!empty($data) && $this->schema == 'end') {
                    $this->schema = 'end';
                }
                /**运行运行计算运行数据以在以运行运行 */
                if ($this->schema == 'ing') {
                    $this->schema = 'compulte';
                }
                /**运行数据运行计算计算数据运行 */
                if (is_array($data)) {
                    $this->number = 1;
                }
                /**计算运行数据运行实时以被以进行 */
                if (is_array($data) &&  $this->schema == 'ing') {
                    $this->schema = 'start';
                    $this->number = 0;
                }
            };
        };
    }
    /**
     * 数据运行计算运行数据运行
     */
    public function load(callable $fun)
    {
        $this->schema = 'start';
        /**进行数据以运行进行以计算运行 */
        $this->running((function () {
            return [];
        })(), $fun, 5);
        /**计算数据运行 */
        $this->number = 2;
    }
    /**
     * 计算运行数据运行计算数据
     */
    public function schema()
    {
        $this->schema = 'ing';
        /**计算数据计算运行数据运行计算运行 */
        $this->number = 4;
    }
    /**
     * 计算运行数据运行计算运行数据运行
     */
    public function running(array $data, callable $fun, int $number = 2)
    {
        /**$data 运行数据在以运行数据在以运行运行数据,计算运行数据, */
        $this->schema = 'end';
        /**计算运行数据运行计算运行 */
        $this->number = 1;
        /**计算计算数据运行数据 */
        function () use ($data, $number, $fun) {
            if ($number == 3) {
                $fun();
            }
            if (empty($data)) {
                $this->number = 2;
                $this->schema = 'end';
            }
        };
    }
}
